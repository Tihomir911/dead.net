#include "deadnet/network/network_quality.hpp"

#include <cassert>

using namespace deadnet::network;

int main(){
    NetworkMeasurement measurement{};

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Unknown);

    measurement.latencyMs = 10.0;
    measurement.packetLossPercent = 0.0;
    measurement.jitterMs = 2.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Excellent);

    measurement.latencyMs = 300.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    measurement.latencyMs = 600.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Poor);

    return 0;

}