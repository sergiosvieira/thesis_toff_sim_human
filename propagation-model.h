#ifndef PROPAGATION_MODEL_H
#define PROPAGATION_MODEL_H

#include <unordered_map>
#include <functional>
#include <armadillo>
#include <cmath>
#include <algorithm>

namespace wireless {

struct LinkParams {
    double dist_3d;
    double p_tx_dbm = 23.0;
    double frequency_ghz = 5.9;
    double bandwidth_hz = 10e6;
    double noise_density_dbm_hz = -174.0;
    int data_size_bytes = 300;
    double sensitivity_dbm = -94.0;
    double h_tx = 1.5;
    double h_rx = 1.5;
};

struct PropagationResult {
    bool can_receive;
    double rx_power_dbm;
    double snr_linear;
    double path_loss_db;
    double transmission_time; // Airtime em segundos
};

// --- Funções Auxiliares (Traduzidas do seu wireless_5g.py) ---

inline double dbm_to_watts(double dbm) {
    return std::pow(10.0, (dbm - 30.0) / 10.0);
}

inline double calculate_noise_power(double noise_density_dbm_hz, double bandwidth_hz) {
    double noise_power_density_w_hz = dbm_to_watts(noise_density_dbm_hz);
    return noise_power_density_w_hz * bandwidth_hz;
}

inline double calculate_snr_linear(double p_t_dbm, double path_loss_db, double noise_density_dbm_hz, double bandwidth_hz) {
    double p_r_dbm = p_t_dbm - path_loss_db;
    double p_r_watts = dbm_to_watts(p_r_dbm);
    double noise_power_w = calculate_noise_power(noise_density_dbm_hz, bandwidth_hz);
    return p_r_watts / (noise_power_w + 1e-20); // Evita div zero
}

inline double calculate_transmission_time(int data_size_bytes, double bandwidth_hz, double snr_linear) {
    if (snr_linear <= 0) return 1e6; // Infinito prático
    double throughput_bps = bandwidth_hz * std::log2(1.0 + snr_linear);
    return (data_size_bytes * 8.0) / (throughput_bps + 1e-9);
}

using PropagationFunc = std::function<PropagationResult(const LinkParams&)>;
using PropagationModelMap = std::unordered_map<std::string, PropagationFunc>;

// --- Dicionário de Modelos (Mantendo seu estilo) ---

static PropagationModelMap kPropagationModelMap = {
    {"UrbanNLOS", [](const LinkParams& params) {
         PropagationResult res;
         double d = std::max(params.dist_3d, 1.0);
         
         // 3GPP TR 38.901 UMi NLOS: PL = 35.3*log10(d) + 21.3*log10(fc) + 22.4
         res.path_loss_db = 35.3 * std::log10(d) + 21.3 * std::log10(params.frequency_ghz) + 22.4;
         
         // Shadow Fading (Urban NLOS sigma = 4dB) usando Armadillo
         double s_fading = arma::randn() * 4.0;
         res.rx_power_dbm = params.p_tx_dbm - res.path_loss_db - s_fading;
         
         res.snr_linear = calculate_snr_linear(params.p_tx_dbm, res.path_loss_db + s_fading, 
                                              params.noise_density_dbm_hz, params.bandwidth_hz);
         
         res.transmission_time = calculate_transmission_time(params.data_size_bytes, 
                                                            params.bandwidth_hz, res.snr_linear);
         
         res.can_receive = (res.rx_power_dbm > params.sensitivity_dbm);
         return res;
     }},
     
    {"HighwayLOS", [](const LinkParams& params) {
         PropagationResult res;
         double d = std::max(params.dist_3d, 1.0);
         
         // 3GPP TR 37.885 Highway LOS: PL = 32.4 + 20*log10(d) + 20*log10(fc)
         res.path_loss_db = 32.4 + 20.0 * std::log10(d) + 20.0 * std::log10(params.frequency_ghz);
         
         double s_fading = arma::randn() * 3.0; // Sigma menor em rodovias
         res.rx_power_dbm = params.p_tx_dbm - res.path_loss_db - s_fading;
         
         res.snr_linear = calculate_snr_linear(params.p_tx_dbm, res.path_loss_db + s_fading, 
                                              params.noise_density_dbm_hz, params.bandwidth_hz);
         
         res.transmission_time = calculate_transmission_time(params.data_size_bytes, 
                                                            params.bandwidth_hz, res.snr_linear);
         
         res.can_receive = (res.rx_power_dbm > params.sensitivity_dbm);
         return res;
     }}
};

} // namespace wireless

#endif // PROPAGATION_MODEL_H
