#pragma once

#include "deadnet/geography/geographic_coordinate.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace deadnet::geography {

    class GeographicRoute {
    
        public:
        
            using PointList = std::vector<GeographicCoordinate>;

            [[nodiscard]] bool addPoint(const GeographicCoordinate& point);

            [[nodiscard]] bool addPoint(double latitude, double longitude);

            void clear() noexcept;

            [[nodiscard]] bool empty() const noexcept;

            [[nodiscard]] std::size_t pointCount() const noexcept;

            [[nodiscard]] std::optional<GeographicCoordinate> startPoint() const noexcept;

            [[nodiscard]] std::optional<GeographicCoordinate> endPoint() const noexcept;

            [[nodiscard]] std::optional<double> totalDistanceMeters() const noexcept;

            [[nodiscard]] std::optional<double> totalDistanceKilometers() const noexcept;

            [[nodiscard]] const PointList& points() const noexcept;

        private:

            PointList points_;
    };
}