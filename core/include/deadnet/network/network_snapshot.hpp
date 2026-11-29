#pragma once 

#include "deadnet/network/connection_status.hpp"
#include "deadnet/network/network_interface.hpp"
#include "deadnet/network/network_measurement.hpp"
#include "deadnet/network/network_quality.hpp"

namespace deadnet::network {

    struct NetworkSnapshot {

        ConnectionStatus status{ConnectionStatus::Unknown};

        NetworkQuality quality{NetworkQuality::Unknown};

        NetworkInterface interface{};

        NetworkMeasurement measurement{};
        
    };

}