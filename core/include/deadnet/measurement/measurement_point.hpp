#pragma once

#include "deadnet/geography/geographic_coordinate.hpp"
#include "deadnet/network/network_measurement.hpp"

#include <chrono>
#include <optional>

namespace deadnet::measurement {

    enum class MeasurementStatus {Success = 0, Error};

    struct MeasurementPoint {

        geography::GeographicCoordinate coordinate{};

        std::optional<double> downloadMbps{};
        std::optional<double> uploadMbps{};

        std::optional<double> pingMs{};
        std::optional<double> jitterMs{};

        std::optional<double> packetLossPercent{};

        std::chrono::system_clock::time_point timestamp{};

        network::ConnectionType connectionType{network::ConnectionType::Unknown};

        MeasurementStatus status{ MeasurementStatus::Error};

        [[nodiscard]] bool hasAnyMetric() const noexcept;

        [[nodiscard]] bool hasAllMetrics() const noexcept;

        [[nodiscard]]bool isValid() const noexcept;
    };

}