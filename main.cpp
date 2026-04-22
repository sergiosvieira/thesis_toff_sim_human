#include <iostream>
#include <libsumo/libsumo.h>
#include <spdlog/spdlog.h>
#include <simcpp20/simcpp20.hpp>
#include <argparse/argparse.hpp>
#include <unordered_map>
#include <memory>

#include "vehicle.h"
#include "propagation-model.h"

using namespace simcpp20;

// Avança o SUMO em sincronia com o simcpp20
process<> sumo_step_process(simulation<>& sim, double begin_time) {
    double dt = libsumo::Simulation::getDeltaT();
    while (libsumo::Simulation::getMinExpectedNumber() > 0) {
        libsumo::Simulation::step();
        co_await sim.timeout(dt);
    }
    spdlog::info("No more vehicles. Final SUMO time: {:.2f}", libsumo::Simulation::getTime());
}

// Monitora a entrada e saída de veículos
process<> vehicle_monitor(simulation<>& sim, double begin_time) {
    std::unordered_map<std::string, std::shared_ptr<Vehicle>> active_vehicles;
    double dt = libsumo::Simulation::getDeltaT();

    while (libsumo::Simulation::getMinExpectedNumber() > 0) {
        try {
            double current_sumo_time = libsumo::Simulation::getTime();
            
            for (const auto& id : libsumo::Simulation::getDepartedIDList()) {
                auto v = std::make_shared<Vehicle>(id);
                active_vehicles[id] = v;
                v->run(sim);
                spdlog::info("[{:.2f}] Vehicle {} departed", current_sumo_time, id);
            }

            for (const auto& id : libsumo::Simulation::getArrivedIDList()) {
                if (active_vehicles.count(id)) {
                    active_vehicles[id]->active = false;
                    active_vehicles.erase(id);
                    spdlog::info("[{:.2f}] Vehicle {} arrived", current_sumo_time, id);
                }
            }
        } catch (...) {}
        
        co_await sim.timeout(dt);
    }
}

void configure_parser(argparse::ArgumentParser& parser) {
    parser.add_argument("--sumo-cfg").required();

    parser.add_argument("--begin")
        .help("Start time of the simulation")
        .default_value(0.0)
        .scan<'g', double>();

    parser.add_argument("--end")
        .help("End time of the simulation")
        .default_value(1000.0)
        .scan<'g', double>();
}

int main(int argc, char* argv[]) {
    spdlog::set_pattern("[%^%l%$] %v");
    argparse::ArgumentParser parser("des");
    configure_parser(parser);
    try {
        parser.parse_args(argc, argv);
    } catch (const std::runtime_error& err) {
        std::cerr << err.what() << std::endl << parser;
        return 1;
    }

    double begin_time = parser.get<double>("--begin");
    double end_time = parser.get<double>("--end");

    try {
        // Inicializa o SUMO com o tempo de início desejado
        libsumo::Simulation::load({
            "-c", parser.get<std::string>("--sumo-cfg"),
            "-b", std::to_string(begin_time)
        });
        
        simulation<> sim;
        sumo_step_process(sim, begin_time);
        vehicle_monitor(sim, begin_time);

        spdlog::info("Starting simulation from {:.2f} to {:.2f}...", begin_time, end_time);
        
        // No simcpp20, o tempo sempre começa em 0.0, 
        // então rodamos por (end - begin) segundos.
        if (end_time > begin_time) {
            sim.run_until(end_time - begin_time);
        }
        
        libsumo::Simulation::close();
        spdlog::info("Simulation finished.");
    } catch (const std::exception& e) {
        spdlog::error("Fatal error: {}", e.what());
        return 1;
    }

    return 0;
}
