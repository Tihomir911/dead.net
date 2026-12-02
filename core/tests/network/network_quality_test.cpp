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

    measurement.latencyMs = 120.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.latencyMs = 300.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    measurement.latencyMs = 600.0;

    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Poor);

    measurement.latencyMs = 10.0;
    measurement.packetLossPercent = 2.0;
    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.packetLossPercent = 5.0;
    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);
    
    measurement.packetLossPercent = 10.0;
    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Poor);

    measurement.packetLossPercent = 0.0;
    measurement.jitterMs = 20.0;
    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.jitterMs = 50.0;
    assert(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    NetworkMeasurement completePacketLoss{};

    completePacketLoss.latencyMs = 0.0;
    completePacketLoss.packetLossPercent = 100.0;

    assert(evaluateNetworkQuality(completePacketLoss) == NetworkQuality::Poor);

    return 0;

}