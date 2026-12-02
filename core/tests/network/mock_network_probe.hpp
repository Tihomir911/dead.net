#pragma once

#include "deadnet/network/network_probe.hpp"

namespace deadnet::network {

    class  MockNetworkProbe final : public NetworkProbe {

        public:

        NetworkMeasurement measure() override {
            NetworkMeasurement mesurement{};

            mesurement.latencyMs = 25.0;
            mesurement.jitterMs = 3.0;
            mesurement.packetLossPercent = 0.0;
            mesurement.downloadMbps = 100.0;
            mesurement.uploadMbps = 50.0;

            return mesurement;
        }
    };
}