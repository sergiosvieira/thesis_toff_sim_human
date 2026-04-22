#ifndef SIDELINK_NR_H
#define SIDELINK_NR_H

#include <vector>
#include <memory>
#include <simcpp20/simcpp20.hpp>
#include <spdlog/spdlog.h>
#include "propagation-model.h"
#include "vehicle.h"

namespace wireless {

struct SidelinkPacket {
    std::string sender_id;
    int size_bytes;
    double timestamp;
    // Adicione outros campos se necessário
};

class SidelinkChannel {
public:
    std::vector<std::shared_ptr<Vehicle>> vehicles;
    simcpp20::simulation<>& sim;
    std::string model_name = "UrbanNLOS";

    SidelinkChannel(simcpp20::simulation<>& s) : sim(s) {}

    void broadcast(SidelinkPacket pkt, arma::vec sender_pos) {
        propagate(pkt, sender_pos);
    }

private:
    simcpp20::process<> propagate(SidelinkPacket pkt, arma::vec sender_pos) {
        auto it = kPropagationModelMap.find(model_name);
        if (it == kPropagationModelMap.end()) co_return;

        for (auto& v : vehicles) {
            if (v->id == pkt.sender_id || !v->active) continue;

            // 1. Parâmetros do Link (Sidelink Mode 2 / Rel. 16)
            LinkParams params;
            params.dist_3d = arma::norm(sender_pos - v->get_pos());
            params.data_size_bytes = pkt.size_bytes;
            params.frequency_ghz = 5.9; // Banda ITS
            params.bandwidth_hz = 10e6;

            // 2. Cálculo Físico via Lambda do Usuário
            auto res = it->second(params);

            if (res.can_receive) {
                // 3. Cálculo de Atraso (Yan 2024)
                // d_prop + airtime (Shannon) + Jitter de Slot (0.5ms médio para SCS 30kHz)
                double d_prop = params.dist_3d / 299792458.0;
                double delay = d_prop + res.transmission_time + 0.00025;
                
                deliver_to(v, pkt, delay);
            }
        }
        co_return;
    }

    simcpp20::process<> deliver_to(std::shared_ptr<Vehicle> v, SidelinkPacket pkt, double delay) { (void)v; (void)pkt;
        co_await sim.timeout(delay);
        // Aqui chamamos o método de recepção do veículo se houver
        // spdlog::debug("[{:.4f}] V{} received packet from V{}", sim.now(), v->id, pkt.sender_id);
    }
};

} // namespace wireless

#endif // SIDELINK_NR_H
