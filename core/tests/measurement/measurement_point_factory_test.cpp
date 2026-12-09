
#include "deadnet/measurement/measurement_point_factory.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace deadnet::measurement;
using namespace deadnet::network;
using deadnet::geography::GeographicCoordinate;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "Test failed: " #condition << "\nFile: " << __FILE__ << "\nLine: " << __LINE__ << '\n'; \
            return EXIT_FAILURE; \
        } \
    } while (false)

int main() {

    const GeographicCoordinate coordinate{56.9496, 24.1052};

    const auto timestamp = std::chrono::system_clock::now();

    SpeedTestResult result;

    result.success = true;
    result.timestamp = timestamp;

    result.downloadMbps = 120.5;
    result.uploadMbps = 45.2;

    result.latencyMs = 18.0;
    result.jitterMs = 2.5;
    result.packetLossPercent = 0.0;

    result.server = "Cloudflare";

    auto point = MeasurementPointFactory::fromSpeedTestResult(result, coordinate, ConnectionType::WiFi);

    CHECK(point.has_value());
    CHECK(point->isValid());

    CHECK(point->status == MeasurementStatus::Success);

    CHECK(point->coordinate == coordinate);
    CHECK(point->timestamp == timestamp);

    CHECK(point->connectionType == ConnectionType::WiFi);

    CHECK(point->downloadMbps.has_value());
    CHECK(*point->downloadMbps == 120.5);

    CHECK(point->uploadMbps.has_value());
    CHECK(*point->uploadMbps == 45.2);

    CHECK(point->pingMs.has_value());
    CHECK(*point->pingMs == 18.0);

    CHECK(point->jitterMs.has_value());
    CHECK(*point->jitterMs == 2.5);

    CHECK(point->packetLossPercent.has_value());
    CHECK(*point->packetLossPercent == 0.0);

    CHECK(point->hasAllMetrics());

    result.error = "Network probe failed";

    auto partialPoint = MeasurementPointFactory::fromSpeedTestResult(result, coordinate, ConnectionType::Cellular);

    CHECK(partialPoint.has_value());
    CHECK(partialPoint->isValid());

    CHECK(partialPoint->hasAnyMetric());
    CHECK(!partialPoint->hasAllMetrics());

    CHECK(partialPoint->downloadMbps.has_value());
    CHECK(partialPoint->uploadMbps.has_value());

    CHECK(!partialPoint->pingMs.has_value());
    CHECK(!partialPoint->jitterMs.has_value());
    CHECK(!partialPoint->packetLossPercent.has_value());

    SpeedTestResult failedResult;

    failedResult.success = false;
    failedResult.timestamp = timestamp;
    failedResult.error = "Server unavailable";

    auto errorPoint = MeasurementPointFactory::fromSpeedTestResult(failedResult, coordinate, ConnectionType::WiFi);

    CHECK(errorPoint.has_value());
    CHECK(errorPoint->isValid());

    CHECK(errorPoint->status == MeasurementStatus::Error);
    CHECK(!errorPoint->hasAnyMetric());

    const GeographicCoordinate invalidCoordinate{91.0, 24.1052};

    auto invalidCoordinatePoint = MeasurementPointFactory::fromSpeedTestResult(failedResult, invalidCoordinate, ConnectionType::WiFi);

    CHECK(!invalidCoordinatePoint.has_value());

    auto invalidConnectionPoint = MeasurementPointFactory::fromSpeedTestResult(failedResult, coordinate, static_cast<ConnectionType>(255));

    CHECK(!invalidConnectionPoint.has_value());

    failedResult.timestamp = {};

    auto invalidTimestampPoint = MeasurementPointFactory::fromSpeedTestResult(failedResult, coordinate, ConnectionType::WiFi);

    CHECK(!invalidTimestampPoint.has_value());

    result.error.clear();
    result.timestamp = timestamp;
    result.downloadMbps = -10.0;

    auto invalidSpeedPoint = MeasurementPointFactory::fromSpeedTestResult(result, coordinate, ConnectionType::WiFi);

    CHECK(!invalidSpeedPoint.has_value());

    result.downloadMbps = 120.5;
    result.packetLossPercent = std::numeric_limits<double>::quiet_NaN();

    auto invalidLossPoint = MeasurementPointFactory::fromSpeedTestResult(result, coordinate, ConnectionType::WiFi);

    CHECK(!invalidLossPoint.has_value());

    return EXIT_SUCCESS;
}
