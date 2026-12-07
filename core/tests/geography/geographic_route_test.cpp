#include "deadnet/geography/geographic_route.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace deadnet::geography;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "Test failed: " #condition << "\nFile: " << __FILE__ << "\nLine: " << __LINE__ << '\n'; \
            return EXIT_FAILURE; \
        }  \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance) \
    CHECK(std::abs((actual) - (expected)) <= (tolerance))

int main() {

    GeographicRoute route;

    CHECK(route.empty());
    CHECK(route.pointCount() == 0);

    CHECK(!route.startPoint().has_value());
    CHECK(!route.endPoint().has_value());

    const auto emptyDistance = route.totalDistanceMeters();

    CHECK(emptyDistance.has_value());
    CHECK_NEAR(*emptyDistance, 0.0, 1e-9);

    const GeographicCoordinate first{0.0, 0.0};

    CHECK(route.addPoint(first));

    CHECK(!route.empty());
    CHECK(route.pointCount() == 1);

    CHECK(route.startPoint().has_value());
    CHECK(route.endPoint().has_value());

    CHECK(*route.startPoint() == first);
    CHECK(*route.endPoint() == first);

    CHECK(route.addPoint(0.0, 1.0));
    CHECK(route.addPoint(0.0, 2.0));

    CHECK(route.pointCount() == 3);

    const auto start = route.startPoint();
    const auto end = route.endPoint();

    CHECK(start.has_value());
    CHECK(end.has_value());

    CHECK((*start == GeographicCoordinate{0.0, 0.0}));
    CHECK((*end == GeographicCoordinate{0.0, 2.0}));

    const auto distanceMeters = route.totalDistanceMeters();

    CHECK(distanceMeters.has_value());

    CHECK_NEAR(*distanceMeters, 222390.16, 2.0);

    const auto distanceKilometers = route.totalDistanceKilometers();

    CHECK(distanceKilometers.has_value());

    CHECK_NEAR(*distanceKilometers, 222.39016, 0.002);

    CHECK(!route.addPoint(91.0, 0.0));
    CHECK(!route.addPoint(0.0, 181.0));

    const GeographicCoordinate invalidPoint{91.0, 0.0};

    CHECK(!route.addPoint(invalidPoint));
    CHECK(route.pointCount() == 3);

    CHECK(route.addPoint(0.0, 2.0));

    CHECK(route.pointCount() == 4);

    const auto distanceWithDuplicate = route.totalDistanceMeters();

    CHECK(distanceWithDuplicate.has_value());

    CHECK_NEAR(*distanceWithDuplicate, *distanceMeters, 1e-9);

    const auto& points = route.points();

    CHECK(points.size() == 4);
    CHECK(points.front() == first);
    CHECK((points.back() == GeographicCoordinate{0.0, 2.0}));

    route.clear();

    CHECK(route.empty());
    CHECK(route.pointCount() == 0);

    CHECK(!route.startPoint().has_value());
    CHECK(!route.endPoint().has_value());

    const auto clearedDistance = route.totalDistanceMeters();

    CHECK(clearedDistance.has_value());
    CHECK_NEAR(*clearedDistance, 0.0, 1e-9);

    CHECK(route.addPoint(56.9496, 24.1052));

    CHECK(route.pointCount() == 1);

    const auto singlePointDistance = route.totalDistanceKilometers();

    CHECK(singlePointDistance.has_value());
    CHECK_NEAR(*singlePointDistance, 0.0, 1e-9);

    return EXIT_SUCCESS;
}