#ifndef PROPAGATION_MODEL_H
#define PROPAGATION_MODEL_H

#include <unordered_map>
#include <functional>
#include <armadillo>

using CanReceiveFunction = std::function<bool(double)>;
using PropagationModelMap = std::unordered_map<std::string, CanReceiveFunction>;

PropagationModelMap kPropagationModelMap = {
    {"UrbanNLOS", [](double dist){
         // Parametros de Configuracao (3 GPP TR 38.901 / Rel . 16)
         const double fc = 5.9;
         // Frequencia ( GHz )
         const double p_tx = 23.0;
         // Potencia Tx ( dBm )
         const double sensitivity = -94.0; // Sensibilidade do r á dio ( dBm )
         if (dist < 1.0) dist = 1.0;
         double pathLoss = 22.9 + 40.0 * arma::log10(dist) + 20.0 * arma::log10(fc);
         double p_rx = p_tx - pathLoss - arma::randu<double>() * 4.0;
         return p_rx > sensitivity;
     }}
};

#endif // PROPAGATION_MODEL_H
