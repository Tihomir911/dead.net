#pragma once

#include "deadnet/geography/geographic_coordinate.hpp"

#include <optional>

namespace deadnet::geography {

    class GeographicBounds {

        public:

        [[nodiscard]] static std::optional<GeographicBounds> fromEdges(double southLatitude, double northLatitude, double westLongitude, double eastLongitube) noexcept;

        [[nodiscard]] double southLatitude() const noexcept;
        [[nodiscard]] double northLatitude() const noexcept;
        [[nodiscard]] double westLongitude() const noexcept;
        [[nodiscard]] double eastLongitude() const noexcept;
    
        [[nodiscard]] bool contains(const GeographicCoordinate& coordinate) const noexcept;

        [[nodiscard]] bool intersects(const GeographicBounds& other) const noexcept;

        private: constexpr GeographicBounds(double southLatitude, double northLatitude, double westLongitude, double eastLongitude) noexcept: southLatitude_(southLatitude), northLatitude_(northLatitude), westLongitude_(westLongitude), eastLongitude_(eastLongitude) {}

        double southLatitude_{};
        double northLatitude_{};
        double westLongitude_{};
        double eastLongitude_{};
    };

}