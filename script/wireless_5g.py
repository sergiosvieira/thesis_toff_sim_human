import pysim5g.path_loss as pl
import random
from functools import lru_cache
import numpy as np

SPEED_LIGHT = 3e8   # Velocidade da luz em m/s
EPSILON = 1e-9      # Pequeno valor para evitar divisão por zero
DBM_TO_WATTS_OFFSET = 30

@lru_cache(maxsize=128)  # Cache para até 128 resultados
def calculate_path_loss(frequency_ghz, distance, ant_height, ant_type, building_height,
                        street_width, settlement_type, type_of_sight, obui_height,
                        above_roof, indoor, seed_value, iterations):
    """Calcula a perda de caminho usando o pysim5g."""
    return pl.path_loss_calculator(
        frequency_ghz,
        distance,
        ant_height,
        ant_type,
        building_height,
        street_width,
        settlement_type,
        type_of_sight,
        obui_height,
        above_roof,
        indoor,
        seed_value,
        iterations
    )

def calculate_5g_metrics(
    data_size: float,
    distance: float,
    bandwidth_hz: float,
    p_t_dbm: float,
    noise_density_dbm_hz: float,
    frequency_ghz: float,
    ant_height: float,
    ant_type: str,
    building_height: float,
    street_width: float,
    settlement_type: str,
    type_of_sight: str,
    obui_height: float,
    above_roof: bool,
    indoor: bool,
    seed_value: int,
    iterations: int
) -> float:
    """
    Calcula o tempo de transmissão considerando path loss, SNR e largura de banda.

    Parâmetros:
        data_size (float): Tamanho dos dados em bytes.
        distance (float): Distância entre transmissor e receptor em metros.
        bandwidth_hz (float): Largura de banda disponível em Hz.
        p_t_dbm (float): Potência de transmissão em dBm.
        noise_density_dbm_hz (float): Densidade de ruído em dBm/Hz.
        Outros parâmetros: Utilizados para calcular path loss com a função path_loss_calculator.

    Retorno:
        float: Tempo de transmissão em segundos.
    """
    # Calcular path loss
    path_loss_db, _ = calculate_path_loss(
        frequency_ghz=frequency_ghz,
        distance=distance,
        ant_height=ant_height,
        ant_type=ant_type,
        building_height=building_height,
        street_width=street_width,
        settlement_type=settlement_type,
        type_of_sight=type_of_sight,
        obui_height=obui_height,
        above_roof=above_roof,
        indoor=indoor,
        seed_value=seed_value,
        iterations=iterations
    )
    # Calcular SNR
    snr = calculate_snr(
        p_t_dbm=p_t_dbm,
        path_loss_db=path_loss_db,
        noise_density_dbm_hz=noise_density_dbm_hz,
        bandwidth_hz=bandwidth_hz
    )
    # Calcular throughput usando a fórmula de Shannon
    throughput_bps = bandwidth_hz * np.log2(1 + snr)
    # Converter tamanho dos dados para bits
    data_size_bits = data_size * 8  # Bytes para bits
    # Calcular tempo de transmissão
    transmission_time = data_size_bits / throughput_bps
    # Adicionar latência de rede (valor ajustável)
    latency = 0.01  # Em segundos
    return (transmission_time + latency), path_loss_db, snr, throughput_bps


def dbm_to_watts(dbm):
    """
    Converte potência de dBm para Watts.
    
    Parâmetros:
        dbm (float): Potência em dBm.

    Retorno:
        float: Potência em Watts.
    
    Notas:
    - 0 dBm corresponde a 1 mW (miliwatt).
    - Para converter dBm em Watts utiliza-se a fórmula:
        P(W) = 10 ^ ((P(dBm) - 30) / 10).
    - Subtrai-se 30 porque 0 dBm = 1 mW e 1 W = 1000 mW, logo 1 W = 30 dBm.
      Portanto, para chegar a Watts, precisamos normalizar a escala. 
    """
    return 10 ** ((dbm - DBM_TO_WATTS_OFFSET) / 10)


def calculate_received_power_watts(p_t_dbm, path_loss_db):
    """
    Calcula a potência recebida (P_r) em Watts.
    
    Parâmetros:
        p_t_dbm (float): Potência de transmissão em dBm.
        path_loss_db (float): Perda de percurso (Path Loss) em dB.
    
    Retorno:
        float: Potência recebida em Watts.
    
    Notas:
    - A potência recebida em dBm é obtida subtraindo-se a perda de percurso da potência transmitida:
        P_r(dBm) = P_t(dBm) - Path_Loss(dB).
    - Em seguida, converte-se a potência recebida de dBm para Watts com `dbm_to_watts`.
    """
    p_r_dbm = p_t_dbm - path_loss_db
    p_r_watts = dbm_to_watts(p_r_dbm)
    return p_r_watts


def calculate_noise_power(noise_density_dbm_hz, bandwidth_hz):
    """
    Calcula a potência total de ruído (N) em Watts.
    
    Parâmetros:
        noise_density_dbm_hz (float): Densidade de potência de ruído em dBm/Hz.
        bandwidth_hz (float): Largura de banda em Hz.
    
    Retorno:
        float: Potência de ruído em Watts.
    
    Notas:
    - Primeiro convertemos a densidade de potência de ruído de dBm/Hz para W/Hz:
        N0(W/Hz) = 10 ^ ((noise_density_dbm_hz - 30) / 10)
      Aqui subtrai-se 30 para converter de dBm (miliwatts) para Watts, da mesma forma que na potência.
    - Em seguida, multiplicamos a densidade espectral de ruído (W/Hz) pela largura de banda (Hz) 
      para obter a potência total de ruído (W):
        N(W) = N0(W/Hz) * B(Hz)
    - Essa multiplicação é necessária porque a densidade espectral é dada por unidade de frequência (Hz). 
      Ao integrar (multiplicar) pela banda, obtemos a potência total na faixa de frequência de interesse.
    """
    noise_power_density_w_hz = dbm_to_watts(noise_density_dbm_hz)
    noise_power_w = noise_power_density_w_hz * bandwidth_hz
    return noise_power_w


def calculate_snr(p_t_dbm, path_loss_db, noise_density_dbm_hz, bandwidth_hz):
    """
    Calcula a relação sinal-ruído (SNR) em escala linear.
    
    Parâmetros:
        p_t_dbm (float): Potência de transmissão em dBm.
        path_loss_db (float): Perda de percurso em dB.
        noise_density_dbm_hz (float): Densidade de ruído em dBm/Hz.
        bandwidth_hz (float): Largura de banda em Hz.
    
    Retorno:
        float: SNR em escala linear (razão entre P_r e N).
    
    Notas:
    - Primeiro obtemos a potência recebida (P_r) em Watts.
    - Depois obtemos a potência de ruído (N) em Watts.
    - O SNR é a razão entre a potência do sinal recebido e a potência do ruído:
        SNR = P_r / N
    - O resultado final é um valor adimensional (razão), porém frequentemente o SNR é convertido em dB.
    """
    # Calcula a potência recebida em Watts
    p_r_watts = calculate_received_power_watts(p_t_dbm, path_loss_db)
    
    # Calcula a potência de ruído em Watts
    noise_power = calculate_noise_power(noise_density_dbm_hz, bandwidth_hz)
    
    # Calcula SNR (razão entre P_r e N)
    snr = p_r_watts / noise_power

    return snr

def transmission_power(d, f, s, m):
    # Calcula a potência de transmissão necessária para uma comunicação entre transmissor e receptor.
    # d (float): Distância entre o transmissor e o receptor em metros.
    # f (float): Frequência de operação em Hz.
    # s (float): Sensibilidade mínima do receptor em dBm.
    # m (float): Margem de desempenho para compensar flutuações do sinal em dB.
    if d == 0 or f == 0:
        return 0
    d = max(d, EPSILON)
    f = max(f, EPSILON)
    loss = np.sum(20* np.log10([d, f, 4*np.pi/SPEED_LIGHT]))
    return s + loss + m


def calculate_bandwidth(rate_bps, snr):
    """
    Calcula a largura de banda necessária com base na taxa de upload e SNR.

    Parâmetros:
        upload_rate_bps (float): Taxa de upload em bits por segundo (bps).
        snr (float): Relação sinal-ruído (Signal-to-Noise Ratio).

    Retorno:
        float: Largura de banda em Hz.
    """
    if rate_bps <= 0 or snr <= 0:
        raise ValueError("A taxa de upload e o SNR devem ser maiores que zero.")

    # Calcular largura de banda usando a fórmula inversa de Shannon
    bandwidth_hz = rate_bps / np.log2(1 + snr)

    return bandwidth_hz


# def transmission_time(d, bw_hz, snr):
#     # Calcula o tempo de transmissão necessário para enviar uma quantidade de dados.
#     # d: Tamanho dos dados em bytes.
#     # r: Taxa de transmissão (upload ou download) em Mbps.
#     # Retorno: Tempo de transmissão em segundos.    
#     if d == 0:
#         return 0
#     d_ = d * 8 # converte em bits
#     throughput = bw_hz * np.log2(1 + snr)  # Throughput em bits por segundo
#     v_ = 1
#     if noise:
#         # coeficiente variável com base em log(tamanho)    
#         d_ *= (1 + 0.1 * np.log10(d))
#         # Fator de variabilidade
#         v_ = np.random.normal(1, 0.05)
#         d_ *= v_
#     return d_ / throughput


def calculate_rsrp(pt_dbm, pathloss_db, num_elements):
    """
    Calcula o RSRP (Reference Signal Received Power) em Watts.
    
    Parâmetros:
        pt_dbm (float): Potência transmitida em dBm.
        pathloss_db (float): Perda de percurso em dB.
        num_elements (int): Número de elementos de recurso (RE) medidos (adimensional).

    Retorno:
        float: RSRP médio em Watts.
    
    Explicações e Unidades:
    - pt_dbm (dBm): Unidade logarítmica relativa a 1 mW. (0 dBm = 1 mW)
    - pathloss_db (dB): Atenuação em escala logarítmica.
    - num_elements (adimensional): Contagem de quantos elementos de recurso são medidos.
    
    Passos:
    1. Gera amostras de fading Rayleigh para representar a variação de amplitude do canal.
       A saída do Rayleigh é uma amplitude adimensional.
    2. Converte a amplitude para dB: como dB é uma medida logarítmica de potência e potência ∝ amplitude²,
       a conversão é feita com 20*log10(amplitude).
    3. Calcula a potência recebida por elemento (em dBm) somando pt_dbm, subtraindo pathloss_db e adicionando o efeito de fading em dB.
    4. Converte cada potência de dBm para Watts.
    5. Faz a média da potência em Watts entre todos os elementos, resultando no RSRP em Watts.
    """
    # Gera fatores de amplitude Rayleigh (adimensional)
    fading = np.random.rayleigh(scale=1.0, size=num_elements)  # amplitude (sem unidade)
    
    # Converte amplitude para dB. 20*log10(amplitude) pois amplitude² ∝ potência
    fading_db = 20 * np.log10(fading)
    
    # Potência recebida por elemento em dBm
    pr_dbm = pt_dbm - pathloss_db + fading_db
    
    # Converte cada elemento de dBm para Watts: P(W) = 10^((dBm-30)/10)
    pr_watts = 10 ** ((pr_dbm - DBM_TO_WATTS_OFFSET) / 10)
    
    # Média da potência em Watts entre os elementos
    rsrp_watts = np.mean(pr_watts)
    
    return rsrp_watts


def calculate_rsrq(rsrp_w, interference_w, noise_w, num_subcarriers):
    """
    Calcula o RSRQ (Reference Signal Received Quality).

    Parâmetros:
        rsrp_w (float): RSRP em Watts.
        interference_w (float): Potência de interferência total em Watts.
        noise_w (float): Potência do ruído total em Watts.
        num_subcarriers (int): Número de subportadoras (adimensional).

    Retorno:
        float: RSRQ (adimensional). Pode ser convertido para dB posteriormente.
    
    Explicações e Unidades:
    - rsrp_w: potência do sinal de referência em escala linear (W).
    - interferencia_w: potência de interferência em W.
    - ruido_w: potência de ruído em W.
    - num_subcarriers: quantidade de subportadoras (adimensional).
    
    Passos:
    1. Calcula o RSSI = RSRP + interferência + ruído.
    2. Aplica a fórmula: RSRQ = (N * RSRP) / RSSI, onde N é o número de subportadoras.
    """
    rssi_w = rsrp_w + interference_w + noise_w
    rsrq = (num_subcarriers * rsrp_w) / rssi_w
    return rsrq

def simulate_transmission_failure(snr: float, threshold: float = 5.0) -> bool:
    """
    Simula falha de transmissão com base no SNR.
    
    Parâmetros:
        snr (float): Relação sinal-ruído calculada.
        threshold (float): Limite de SNR abaixo do qual a probabilidade de falha aumenta.

    Retorno:
        bool: True se a transmissão falhar, False caso contrário.
    """
    # Probabilidade de falha inversamente proporcional ao SNR
    failure_probability = min(1.0, max(0.1, 1.0 - (snr / threshold)))
    return random.random() < failure_probability
