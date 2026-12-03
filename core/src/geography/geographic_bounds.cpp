
#include "deadnet/geography/geographic_bounds.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace deadnet::geography {

namespace {

struct LongitudeInterval {
    double west;
    double east;
};

struct LongitudeIntervals {
    std::array<LongitudeInterval, 2> intervals{};
    std::size_t count{};
};

[[nodiscard]] LongitudeIntervals splitLongitudeRange(double west, double east) noexcept {

    LongitudeIntervals result{};

    if (west <= east) {
        result.intervals[0] = {west, east};
        result.count = 1;
    } else {
        result.intervals[0] = {
            west, GeographicCoordinate::MAX_LONGITUDE
        };

        result.intervals[1] = {
            GeographicCoordinate::MIN_LONGITUDE, east
        };

        result.count = 2;
    }

    return result;
}

[[nodiscard]] bool longitudeRangesOverlap(double westA, double eastA, double westB, double eastB) noexcept {
   
    const LongitudeIntervals a = splitLongitudeRange(westA, eastA);

    const LongitudeIntervals b = splitLongitudeRange(westB, eastB);

    for (std::size_t i = 0; i < a.count; ++i) {
        
        for (std::size_t j = 0; j < b.count; ++j) {
            
            const bool overlaps = a.intervals[i].west <= b.intervals[j].east && b.intervals[j].west <= a.intervals[i].east;

            if (overlaps) {
                return true;
            }
        }
    }

    const bool touchesDateLine = (eastA == GeographicCoordinate::MAX_LONGITUDE && westB == GeographicCoordinate::MIN_LONGITUDE) || (eastB == GeographicCoordinate::MAX_LONGITUDE && westA == GeographicCoordinate::MIN_LONGITUDE);

    return touchesDateLine;
}

}

std::optional<GeographicBounds>

GeographicBounds::fromEdges(
    
    double southLatitude, double northLatitude, double westLongitude, double eastLongitude) noexcept {

    const bool validLatitudes = std::isfinite(southLatitude) && std::isfinite(northLatitude) && southLatitude >= GeographicCoordinate::MIN_LATITUDE && northLatitude <= GeographicCoordinate::MAX_LATITUDE && southLatitude <= northLatitude;

    const bool validLongitudes = std::isfinite(westLongitude) && std::isfinite(eastLongitude) && westLongitude >= GeographicCoordinate::MIN_LONGITUDE && westLongitude <= GeographicCoordinate::MAX_LONGITUDE && eastLongitude >= GeographicCoordinate::MIN_LONGITUDE && eastLongitude <= GeographicCoordinate::MAX_LONGITUDE;

    if (!validLatitudes || !validLongitudes) {

        return std::nullopt;

    }

    return GeographicBounds{southLatitude, northLatitude, westLongitude, eastLongitude};
}

double GeographicBounds::southLatitude() const noexcept {

    return southLatitude_;

}

double GeographicBounds::northLatitude() const noexcept {

    return northLatitude_;

}

double GeographicBounds::westLongitude() const noexcept {

    return westLongitude_;

}

double GeographicBounds::eastLongitude() const noexcept {

    return eastLongitude_;

}

bool GeographicBounds::contains(const GeographicCoordinate& coordinate) const noexcept {

    if (!coordinate.isValid()) {
        return false;
    }

    const double latitude = coordinate.latitude();
    const double longitude = coordinate.longitude();

    const bool latitudeInside = latitude >= southLatitude_ && latitude <= northLatitude_;

    bool longitudeInside = false;

    if (westLongitude_ <= eastLongitude_) {

        longitudeInside = longitude >= westLongitude_ && longitude <= eastLongitude_;
        
        longitudeInside = longitudeInside || (longitude == GeographicCoordinate::MIN_LONGITUDE && eastLongitude_ == GeographicCoordinate::MAX_LONGITUDE) || (longitude == GeographicCoordinate::MAX_LONGITUDE && westLongitude_ == GeographicCoordinate::MIN_LONGITUDE);
    
    } else {
        
        longitudeInside = longitude >= westLongitude_ || longitude <= eastLongitude_;
    }

    return latitudeInside && longitudeInside;
}

bool GeographicBounds::intersects(const GeographicBounds& other) const noexcept {

    const bool latitudeOverlap = southLatitude_ <= other.northLatitude_ && other.southLatitude_ <= northLatitude_;

    if (!latitudeOverlap) {
        return false;
    }

    return longitudeRangesOverlap(westLongitude_, eastLongitude_, other.westLongitude_, other.eastLongitude_);
}

}
