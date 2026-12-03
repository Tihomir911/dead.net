
#include "deadnet/network/network_quality.hpp"

#include <cstdlib>
#include <iostream>

using namespace deadnet::network;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "Test failed: " #condition           \
                      << "\nFile: " << __FILE__               \
                      << "\nLine: " << __LINE__ << '\n';       \
            return EXIT_FAILURE;                              \
        }                                                     \
    } while (false)

int main() {

    NetworkMeasurement measurement{};

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Unknown);

    measurement.latencyMs = 10.0;
    measurement.packetLossPercent = 0.0;
    measurement.jitterMs = 2.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Excellent);

    measurement.latencyMs = 120.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.latencyMs = 300.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    measurement.latencyMs = 600.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Poor);

    measurement.latencyMs = 10.0;
    measurement.packetLossPercent = 2.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.packetLossPercent = 5.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    measurement.packetLossPercent = 10.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Poor);

    measurement.packetLossPercent = 0.0;
    measurement.jitterMs = 20.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Good);

    measurement.jitterMs = 50.0;

    CHECK(evaluateNetworkQuality(measurement) == NetworkQuality::Fair);

    NetworkMeasurement completePacketLoss{};

    completePacketLoss.latencyMs = 0.0;
    completePacketLoss.packetLossPercent = 100.0;

    CHECK(evaluateNetworkQuality(completePacketLoss) == NetworkQuality::Poor);

    return EXIT_SUCCESS;
}
