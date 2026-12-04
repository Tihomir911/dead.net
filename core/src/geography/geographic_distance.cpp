
#include "deadnet/geography/geographic_distance.hpp"

#include <algorithm>
#include <cmath>

namespace deadnet::geography {

namespace {

    constexpr double PI = 3.14159265358979323846;
    constexpr double DEGREES_TO_RADIANS = PI / 180.0;
    constexpr double RADIANS_TO_DEGREES = 180.0 / PI;

    constexpr double EPSILON = 1e-12;

    [[nodiscard]] double toRadians(double degrees) noexcept {
        
        return degrees * DEGREES_TO_RADIANS;
    
    }

    [[nodiscard]] double toDegrees(double radians) noexcept {

        return radians * RADIANS_TO_DEGREES;

    }

    [[nodiscard]] double normalizeBearing(double degrees) noexcept {
        double result = std::fmod(degrees, 360.0);

        if (result < 0.0) {
        
            result += 360.0;
        
        }

        return result;
    }

    [[nodiscard]] double normalizeLongitude(double degrees) noexcept {
        double result = std::fmod(degrees + 180.0, 360.0);

        if (result < 0.0) {
            
            result += 360.0;
        
        }

        return result - 180.0;
    }

    struct Vector3 {
        double x;
        double y;
        double z;
    };

    [[nodiscard]] Vector3 toVector(const GeographicCoordinate& coordinate) noexcept {

        const double latitude = toRadians(coordinate.latitude());
        const double longitude = toRadians(coordinate.longitude());

        const double cosLatitude = std::cos(latitude);

            return {
                cosLatitude * std::cos(longitude), cosLatitude * std::sin(longitude), std::sin(latitude)
           };
        }

    }

    bool GeographicDistance::isValidPair(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept {
        
        return first.isValid() && second.isValid();
    
    }

    std::optional<double> GeographicDistance::distanceMeters(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept {

        if (!isValidPair(first, second)) {
            
            return std::nullopt;
    
        }

        const double latitude1 = toRadians(first.latitude());
        const double latitude2 = toRadians(second.latitude());

        const double latitudeDifference = latitude2 - latitude1;
        const double longitudeDifference = toRadians(second.longitude() - first.longitude());

        const double sinLatitude = std::sin(latitudeDifference / 2.0);

        const double sinLongitude = std::sin(longitudeDifference / 2.0);

        const double haversine = sinLatitude * sinLatitude + std::cos(latitude1) * std::cos(latitude2) * sinLongitude * sinLongitude;

        const double centralAngle = 2.0 * std::asin(std::sqrt(std::clamp(haversine, 0.0, 1.0)));

        return EARTH_MEAN_RADIUS_METERS * centralAngle;
    
    }

    std::optional<double> GeographicDistance::distanceKilometers( const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept {

        const auto distance = distanceMeters(first, second);

            if (!distance) {
        
                return std::nullopt;
    
            }

        return *distance / 1000.0;
    }

    std::optional<double> GeographicDistance::initialBearing(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept {
    
        if (!isValidPair(first, second)) {
    
            return std::nullopt;
    
        }

        const double latitude1 = toRadians(first.latitude());
        const double latitude2 = toRadians(second.latitude());

        const double longitudeDifference = toRadians(second.longitude() - first.longitude());

        const double y = std::sin(longitudeDifference) * std::cos(latitude2);

        const double x = std::cos(latitude1) * std::sin(latitude2) - std::sin(latitude1) * std::cos(latitude2) * std::cos(longitudeDifference);

        if (std::abs(x) < EPSILON && std::abs(y) < EPSILON) {
        
            return std::nullopt;
        
        }

        const double bearing = toDegrees(std::atan2(y, x));

        return normalizeBearing(bearing);
    }

    std::optional<double> GeographicDistance::finalBearing(const GeographicCoordinate& first, const GeographicCoordinate& second) noexcept {

        if (!isValidPair(first, second)) {
        
        return std::nullopt;
        
        }

        const double latitude1 = toRadians(first.latitude());
        const double latitude2 = toRadians(second.latitude());

        const double longitudeDifference = toRadians(second.longitude() - first.longitude());

        const double y = std::sin(longitudeDifference) * std::cos(latitude1);

        const double x = -std::sin(latitude1) * std::cos(latitude2) + std::cos(latitude1) * std::sin(latitude2) * std::cos(longitudeDifference);

    
        if (std::abs(x) < EPSILON && std::abs(y) < EPSILON) {
            
            return std::nullopt;
    
        }

        const double bearing = toDegrees(std::atan2(y, x));

        return normalizeBearing(bearing);
    }

    std::optional<GeographicCoordinate>
    GeographicDistance::intermediatePoint( const GeographicCoordinate& first, const GeographicCoordinate& second, double fraction) noexcept {

        if (!isValidPair(first, second) || !std::isfinite(fraction) || fraction < 0.0 || fraction > 1.0) {

            return std::nullopt;
        
        }

        if (fraction == 0.0) {
            return first;
        }

        if (fraction == 1.0) {
            return second;
        }

        const Vector3 a = toVector(first);
        const Vector3 b = toVector(second);

        const double dotProduct = std::clamp(a.x * b.x + a.y * b.y + a.z * b.z, -1.0, 1.0);

        const double angle = std::acos(dotProduct);
        const double sinAngle = std::sin(angle);

        if (angle < EPSILON) {
            return first;
        }

        if (std::abs(PI - angle) < EPSILON) {
            return std::nullopt;
        }

        const double weightA = std::sin((1.0 - fraction) * angle) / sinAngle;

        const double weightB = std::sin(fraction * angle) / sinAngle;

        const double x = weightA * a.x + weightB * b.x;
        const double y = weightA * a.y + weightB * b.y;
        const double z = weightA * a.z + weightB * b.z;

        const double latitude = toDegrees(std::atan2(z, std::hypot(x, y)));

        const double longitude = normalizeLongitude(toDegrees(std::atan2(y, x)));

        return GeographicCoordinate::fromDegrees(latitude, longitude);
    }

}
