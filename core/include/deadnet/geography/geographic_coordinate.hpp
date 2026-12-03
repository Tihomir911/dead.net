#pragma once

#include <optional>

namespace deadnet::geography {

    class GeographicCoordinate {

        public:

            static constexpr double MIN_LATITUDE = -90.0;            
            static constexpr double MAX_LARIRUDE = 90.0;

            static constexpr double MIN_LONGITUBE = -180.0;
            static constexpr double MAX_LONGITUDE = 180.0;

            constexpr GeographicCoordinate() noexcept = default;

            constexpr GeographicCoordinate(double latitude, double longitude) noexcept : latitude_(latitude), longitude_(longitude) {}

            [[nodiscard]] double latitude() const noexcept;
            [[nodiscard]] double longitude() const noexcept;

            [[nodiscard]] bool isLatitudeValid() const noexcept;
            [[nodiscard]] bool isLongitudeValid() const noexcept;
            [[nodiscard]] bool isValid() const noexcept;

            [[nodiscard]] std::optional<GeographicCoordinate> mormalizad() const noexcept;

            [[nodiscard]] static std::optional<GeographicCoordinate> fromDegrees(double latitude, double longitude) noexcept;

            [[nodiscard]] bool operator==(const GeographicCoordinate& other) const noexcept = default;

        private:
            double latitude_{0.0};
            double longitude_{0.0};
    };
    
}