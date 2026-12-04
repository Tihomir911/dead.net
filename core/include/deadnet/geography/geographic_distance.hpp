#pragma once

#include "deadnet/geography/geographic_coordinate.hpp"

#include <optional>
#include <iostream>

namespace deadnet::geography {
    class GeographicDistance {
    
    public:
        static constexpr double EARTH_MEAN_RADIUS_METERS = 6'371'008.8;
    
        [[nodiscard]] static bool isValidPair(const GeographicCoordinate&, const GeographicCoordinate& second) noexcept;

        [[nodiscard]] static std::optional<double> distanceMeters(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept;

        [[nodiscard]] static std::optional<double> distanceKilometers(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept;

        [[nodiscard]] static std::optional<double> initialBearing(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept;

        [[nodiscard]] static std::optional<double> finalBearing(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept;

        [[nodiscard]] static std::optional<GeographicCoordinate> intermediatePoint(const GeographicCoordinate& first, const GeographicCoordinate& second, double fraction) noexcept;
    
    };    
}