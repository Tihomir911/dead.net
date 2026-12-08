#include "deadnet/measurement/measurement_point.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace deadnet::measurement;
using deadnet::geography::GeographicCoordinate;
using deadnet::network::ConnectionType;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "Test failed: " #condition << "\nFile: " << __FILE__ << "\nLine: " << __LINE__ << '\n'; \
            return EXIT_FAILURE; \
        } \
    } while (false)

int main() {

    MeasurementPoint point;

    CHECK(!point.isValid());

    point.coordinate = GeographicCoordinate{56.9496, 24.1052};

    point.timestamp = std::chrono::system_clock::now();

    point.connectionType = ConnectionType::WiFi;

    point.status = MeasurementStatus::Success;

    point.downloadMbps = 120.5;
    point.uploadMbps = 45.2;

    point.pingMs = 18.0;
    point.jitterMs = 2.5;

    point.packetLossPercent = 0.0;

    CHECK(point.isValid());

    CHECK(point.hasAnyMetric());
    CHECK(point.hasAllMetrics());

    CHECK(point.downloadMbps.has_value());
    CHECK(*point.downloadMbps == 120.5);

    CHECK(point.packetLossPercent.has_value());
    CHECK(*point.packetLossPercent == 0.0);

    point.uploadMbps.reset();

    CHECK(point.isValid());
    CHECK(point.hasAnyMetric());
    CHECK(!point.hasAllMetrics());

    point.uploadMbps = -10.0;

    CHECK(!point.isValid());

    point.uploadMbps = 45.2;

    point.pingMs = std::numeric_limits<double>::infinity();

    CHECK(!point.isValid());

    point.pingMs = 18.0;

    point.jitterMs = std::numeric_limits<double>::quiet_NaN();

    CHECK(!point.isValid());

    point.jitterMs = 2.5;

    point.packetLossPercent = 101.0;

    CHECK(!point.isValid());

    point.packetLossPercent = 100.0;

    CHECK(point.isValid());

    point.coordinate = GeographicCoordinate{91.0, 24.1052};

    CHECK(!point.isValid());

    point.coordinate = GeographicCoordinate{56.9496, 24.1052};

    point.status = MeasurementStatus::Error;

    point.downloadMbps.reset();
    point.uploadMbps.reset();

    point.pingMs.reset();
    point.jitterMs.reset();

    point.packetLossPercent.reset();

    CHECK(!point.hasAnyMetric());
    CHECK(!point.hasAllMetrics());
    CHECK(point.isValid());

    point.downloadMbps = 100.0;

    CHECK(!point.isValid());

    point.downloadMbps.reset();

    point.status = static_cast<MeasurementStatus>(255);

    CHECK(!point.isValid());

    return EXIT_SUCCESS;
}