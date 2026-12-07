#include "deadnet/geography/geographic_route.hpp"

#include "deadnet/geography/geographic_distance.hpp"

namespace deadnet::geography {

bool GeographicRoute::addPoint(const GeographicCoordinate& point) {

    if (!point.isValid()) {

        return false;

    }

    points_.push_back(point);

    return true;
}

bool GeographicRoute::addPoint(double latitude, double longitude) {

    const auto point = GeographicCoordinate::fromDegrees(latitude, longitude);

    if (!point.has_value()) {

        return false;

    }

    return addPoint(*point);
}

void GeographicRoute::clear() noexcept {

    points_.clear();

}

bool GeographicRoute::empty() const noexcept {

    return points_.empty();

}

std::size_t GeographicRoute::pointCount() const noexcept {

    return points_.size();

}

std::optional<GeographicCoordinate>

GeographicRoute::startPoint() const noexcept {

    if (points_.empty()) {

        return std::nullopt;

    }

    return points_.front();
}

std::optional<GeographicCoordinate>

GeographicRoute::endPoint() const noexcept {

    if (points_.empty()) {

        return std::nullopt;

    }

    return points_.back();
}

std::optional<double>

GeographicRoute::totalDistanceMeters() const noexcept {

    if (points_.size() < 2) {

        return 0.0;

    }

    double totalDistance = 0.0;

    for (std::size_t i = 1; i < points_.size(); ++i) {

        const auto segmentDistance = GeographicDistance::distanceMeters(points_[i - 1], points_[i]);

        if (!segmentDistance.has_value()) {

            return std::nullopt;

        }

        totalDistance += *segmentDistance;
    }

    return totalDistance;
}

std::optional<double>

GeographicRoute::totalDistanceKilometers() const noexcept {

    const auto distance = totalDistanceMeters();

    if (!distance.has_value()) {

        return std::nullopt;

    }

    return *distance / 1000.0;
}

const GeographicRoute::PointList&

GeographicRoute::points() const noexcept {

    return points_;

}

}