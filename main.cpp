#include <iostream>
#include <libsumo/libsumo.h>
#include <spdlog/spdlog.h>
#include <simcpp20/simcpp20.hpp>
#include <armadillo>
#include <argparse/argparse.hpp>

#include "vehicle.h"

using namespace arma;
using namespace simcpp20;

void configure_parser(argparse::ArgumentParser& parser) {
    parser.add_argument("--sumo-cfg")
    .help("SUMO config file")
        .default_value("");
    parser.add_argument("--timesteps")
        .help("Total of timesteps")
        .default_value(500)
        .scan<'i', int>();
}

process<> simulation_run(simulation<>& sim) {
    while (true) {
        libsumo::Simulation::step();
        co_await sim.timeout(0.1);
    }
}

int main(int argc, char* argv[]) {
    spdlog::set_pattern("[%^%l%$] %v");
    argparse::ArgumentParser parser("des");
    configure_parser(parser);
    try {
        parser.parse_args(argc, argv);
    } catch (const std::runtime_error& err) {
        spdlog::error("{}", err.what());
        return 1;
    }
    std::string sumo_cfg = parser.get<std::string>("--sumo-cfg");
    int timesteps = parser.get<int>("--timesteps");
    if (sumo_cfg.empty()) {
        spdlog::error("No SUMO config file provided. Use --sumo-cfg <file>");
        return 1;
    }
    
    try {
        libsumo::Simulation::load({"-c", sumo_cfg});
    } catch (const libsumo::TraCIException& err) {
        spdlog::error("libsumo error: {}", err.what());
        return 1;
    }

    simulation<> sim;
    simulation_run(sim);
    sim.run_until(static_cast<double>(timesteps));
    libsumo::Simulation::close();
    return 0;
}
