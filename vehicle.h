#ifndef VEHICLE_H
#define VEHICLE_H

#include <string>
#include <armadillo>
#include <libsumo/libsumo.h>
#include <simcpp20/simcpp20.hpp>
#include <spdlog/spdlog.h>
#include <memory>

using namespace simcpp20;
using arma::vec;

struct Vehicle : public std::enable_shared_from_this<Vehicle> {
    std::string id;
    bool active = true;

    Vehicle(const std::string& id_) : id(id_) {}

    process<> run(simulation<>& sim) {
        auto self = shared_from_this();
        while (active) {
            try {
                auto pos = libsumo::Vehicle::getPosition(id);
                curr_pos(0) = pos.x;
                curr_pos(1) = pos.y;
                
                if (static_cast<int>(sim.now()) % 10 == 0) {
                    spdlog::debug("Vehicle {}: pos = ({:.2f}, {:.2f})", id, curr_pos(0), curr_pos(1));
                }
            } catch (...) {
                active = false;
                break;
            }
            co_await sim.timeout(libsumo::Simulation::getDeltaT());
        }
    }

    vec get_pos() const {
        return curr_pos;
    }
protected:
    vec curr_pos = {0.0, 0.0, 1.5};
};

#endif // VEHICLE_H
