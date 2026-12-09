#pragma once

#include "deadnet/measurement/measurement_point.hpp"
#include "deadnet/network/speed_test.hpp"

#include <optional>

namespace deadnet::measurement {

    class measurementPointFactory final  {
        
        public:

            [[nodiscard]] static std::optional<MeasurementPoint> fromSpeedTestResult(const network::SpeedTestResult& result, const geography::GeographicCoordinate& coordinate, network::ConnectionType connectionType) noexcept;

    };
}