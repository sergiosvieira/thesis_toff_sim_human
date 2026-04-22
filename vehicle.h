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
        while (active) {
            try {
                auto pos = libsumo::Vehicle::getPosition(id);
                curr_pos(0) = pos.x;
                curr_pos(1) = pos.y;
                // curr_pos(2) mantido em 1.5m (antena)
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

    // Método modular para recepção de rádio
    void rx_packet(const std::string& sender_id) { (void)sender_id;
        // spdlog::debug("V{} received packet from V{}", id, sender_id);
    }

protected:
    vec curr_pos = {0.0, 0.0, 1.5};
};

#endif // VEHICLE_H
