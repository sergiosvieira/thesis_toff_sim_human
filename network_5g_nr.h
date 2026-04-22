#ifndef NETWORK_5G_NR_H
#define NETWORK_5G_NR_H

#include <simcpp20/simcpp20.hpp>
#include <spdlog/spdlog.h>
#include "propagation-model.h"

namespace wireless {

class V2IChannel {
public:
    simcpp20::simulation<>& sim;
    arma::vec gnb_pos = {100.0, 100.0, 25.0}; // gNB com antena de 25m

    V2IChannel(simcpp20::simulation<>& s) : sim(s) {}

    simcpp20::process<> transmit_to_edge(std::shared_ptr<Vehicle> v, int data_size_bytes) {
        LinkParams params;
        params.dist_3d = arma::norm(v->get_pos() - gnb_pos);
        params.p_tx_dbm = 23.0; // Potência Tx do Veículo para Uplink
        params.frequency_ghz = 3.5; // Banda Sub-6 5G NR
        params.bandwidth_hz = 50e6; // Banda larga para 5G
        params.data_size_bytes = data_size_bytes;
        params.h_tx = 1.5;
        params.h_rx = 25.0;

        auto res = kPropagationModelMap["UrbanNLOS"](params);

        if (res.can_receive) {
            double d_prop = params.dist_3d / 299792458.0;
            // No V2I (Uu) o jitter de sincronismo é menor devido ao gNB centralizado
            double total_delay = d_prop + res.transmission_time + 0.0001; 
            
            co_await sim.timeout(total_delay);
            spdlog::info("[{:.4f}] Task of {} bytes arrived at VEC from V{}", sim.now(), data_size_bytes, v->id);
        } else {
            spdlog::warn("[{:.4f}] V{} failed to reach gNB (SINR too low)", sim.now(), v->id);
        }
    }
};

} // namespace wireless

#endif // NETWORK_5G_NR_H
