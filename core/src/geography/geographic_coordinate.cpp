
#include "deadnet/geography/geographic_coordinate.hpp"

#include <cmath>

namespace deadnet::geography {

double GeographicCoordinate::latitude() const noexcept {

    return latitude_;

}

double GeographicCoordinate::longitude() const noexcept {

    return longitude_;

}

bool GeographicCoordinate::isLatitudeValid() const noexcept {

    return std::isfinite(latitude_) && latitude_ >= MIN_LATITUDE && latitude_ <= MAX_LATITUDE;
}

bool GeographicCoordinate::isLongitudeValid() const noexcept {

    return std::isfinite(longitude_) && longitude_ >= MIN_LONGITUDE && longitude_ <= MAX_LONGITUDE;
}

bool GeographicCoordinate::isValid() const noexcept {
    
    return isLatitudeValid() && isLongitudeValid();
}

std::optional<GeographicCoordinate>
GeographicCoordinate::normalized() const noexcept {

    if (!isLatitudeValid() || !std::isfinite(longitude_)) {

        return std::nullopt;

    }

    double normalizedLongitude = std::fmod(longitude_ + 180.0, 360.0);

    if (normalizedLongitude < 0.0) {

        normalizedLongitude += 360.0;

    }

    normalizedLongitude -= 180.0;

    return GeographicCoordinate{

        latitude_,

        normalizedLongitude

    };
}

std::optional<GeographicCoordinate>

GeographicCoordinate::fromDegrees(double latitude, double longitude) noexcept {

    GeographicCoordinate coordinate{latitude, longitude};

    if (!coordinate.isValid()) {
        return std::nullopt;
    }

    return coordinate;
}

}
