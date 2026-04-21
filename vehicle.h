#ifndef VEHICLE_H
#define VEHICLE_H

#include <string>
#include <armadillo>
#include <libsumo/libsumo.h>
#include <simcpp20/simcpp20.hpp>
#include <spdlog/spdlog.h>

using namespace simcpp20;
using std::string, spdlog::error, spdlog::info;

struct Vehicle {
    std::string id = "";
    arma::vec pos = {0.0, 0.0};
    Vehicle(const string& id_): id(id_) {}
    process<> run(simulation<>& sim) {
        while (true) {
            try {
                auto current_pos = libsumo::Vehicle::getPosition(id);
            } catch (...) {
                error("Vehicle {} not found", id);
            }
            co_await sim.timeout(libsumo::Simulation::getDeltaT());
        }
    }
};

#endif // VEHICLE_H
