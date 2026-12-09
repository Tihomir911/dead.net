
#include "deadnet/measurement/measurement_point_factory.hpp"

#include <iostream>

namespace deadnet::measurement {

    std::optional<MeasurementPoint>
    MeasurementPointFactory::fromSpeedTestResult(const network::SpeedTestResult& result, const geography::GeographicCoordinate& coordinate, network::ConnectionType connectionType) noexcept {

        MeasurementPoint point;

    
        point.coordinate = coordinate;
        point.timestamp = result.timestamp;
        point.connectionType = connectionType;

    
        if (!result.success) {

            point.status = MeasurementStatus::Error;

        } else {

            point.status = MeasurementStatus::Success;

        
            point.downloadMbps = result.downloadMbps;
            point.uploadMbps = result.uploadMbps;

            if (result.error.empty()) {

                point.pingMs = result.latencyMs;
                point.jitterMs = result.jitterMs;
                point.packetLossPercent = result.packetLossPercent;
            }
        }

        if (!point.isValid()) {
            return std::nullopt;
        }

        return point;
    }

}
