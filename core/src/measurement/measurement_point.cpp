#include "deadnet/measurement/measurement_point.hpp"

#include <cmath>

namespace deadnet::measurement {

    namespace {

    bool isMetricValid(const std::optional<double>& metric) noexcept {

        if (!metric.has_value()) {
            return true;
        }

        return std::isfinite(*metric) && *metric >= 0.0;
    }

    bool isConnectionTypeValid(network::ConnectionType connectionType) noexcept {

            switch (connectionType) {

                case network::ConnectionType::Unknown:
                case network::ConnectionType::WiFi:
                case network::ConnectionType::Ethernet:
                case network::ConnectionType::Cellular:
                    return true;
            }

            return false;
        }

    }

    bool MeasurementPoint::hasAnyMetric() const noexcept {

        return downloadMbps.has_value() || uploadMbps.has_value() || pingMs.has_value() || jitterMs.has_value() || packetLossPercent.has_value();

    }

    bool MeasurementPoint::hasAllMetrics() const noexcept {

        return downloadMbps.has_value() && uploadMbps.has_value() && pingMs.has_value() && jitterMs.has_value() && packetLossPercent.has_value();

    }

    bool MeasurementPoint::isValid() const noexcept {

        if (!coordinate.isValid()) {
            return false;
        }

        if (timestamp == std::chrono::system_clock::time_point{}) {
            return false;
        }

        if (!isConnectionTypeValid(connectionType)) {
            return false;
        }

        if (!isMetricValid(downloadMbps) || !isMetricValid(uploadMbps) || !isMetricValid(pingMs) || !isMetricValid(jitterMs) || !isMetricValid(packetLossPercent)) {
            return false;
        }

        if (packetLossPercent.has_value() && *packetLossPercent > 100.0) {
            return false;
        }

        switch (status) {

            case MeasurementStatus::Success:
                return hasAnyMetric();

            case MeasurementStatus::Error:
                return !hasAnyMetric();
        }

        return false;
    }

}