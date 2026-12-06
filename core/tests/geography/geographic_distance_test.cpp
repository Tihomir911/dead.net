#include "deadnet/geography/geographic_distance.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace deadnet::geography;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "Test failed: " #condition << "\nFile: " << __FILE__  << "\nLine: " << __LINE__ << '\n';       \
            return EXIT_FAILURE;                              \
        }                                                     \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                \
    CHECK(std::abs((actual) - (expected)) <= (tolerance))

int main() {

    const GeographicCoordinate origin{0.0, 0.0};
    const GeographicCoordinate eastPoint{0.0, 1.0};

    CHECK(GeographicDistance::isValidPair(origin, eastPoint));

    const GeographicCoordinate invalidPoint{91.0, 0.0};

    CHECK(!GeographicDistance::isValidPair(origin, invalidPoint));

    const auto distance = GeographicDistance::distanceMeters(origin, eastPoint);

    CHECK(distance.has_value());

    CHECK_NEAR(*distance, 111195.08, 1.0);

    const auto distanceKm = GeographicDistance::distanceKilometers(origin, eastPoint);

    CHECK(distanceKm.has_value());

    CHECK_NEAR(*distanceKm, 111.19508, 0.001);

    const auto zeroDistance = GeographicDistance::distanceMeters(origin, origin);

    CHECK(zeroDistance.has_value());

    CHECK_NEAR(*zeroDistance, 0.0, 1e-9);

    const auto reverseDistance = GeographicDistance::distanceMeters(eastPoint, origin);

    CHECK(reverseDistance.has_value());

    CHECK_NEAR(*distance, *reverseDistance, 1e-9);

    CHECK(!GeographicDistance::distanceMeters(origin, invalidPoint).has_value());

    const auto initialBearing = GeographicDistance::initialBearing(origin, eastPoint);

    CHECK(initialBearing.has_value());

    CHECK_NEAR(*initialBearing, 90.0, 1e-9);

    const auto finalBearing = GeographicDistance::finalBearing(origin, eastPoint);

    CHECK(finalBearing.has_value());

    CHECK_NEAR(*finalBearing, 90.0, 1e-9);

    CHECK(!GeographicDistance::initialBearing(origin, origin).has_value());

    CHECK(!GeographicDistance::finalBearing(origin, origin).has_value());

    const GeographicCoordinate destination{0.0, 2.0};

    const auto startPoint = GeographicDistance::intermediatePoint(origin, destination, 0.0);

    CHECK(startPoint.has_value());
    CHECK(*startPoint == origin);

    const auto middlePoint = GeographicDistance::intermediatePoint(origin, destination, 0.5);

    CHECK(middlePoint.has_value());

    CHECK_NEAR(middlePoint->latitude(), 0.0, 1e-9);
    CHECK_NEAR(middlePoint->longitude(), 1.0, 1e-9);

    const auto endPoint = GeographicDistance::intermediatePoint(origin, destination, 1.0);

    CHECK(endPoint.has_value());
    CHECK(*endPoint == destination);

    CHECK(!GeographicDistance::intermediatePoint(origin, destination, -0.1).has_value());

    CHECK(!GeographicDistance::intermediatePoint(origin, destination, 1.1).has_value());

    CHECK(!GeographicDistance::intermediatePoint(origin, destination, std::numeric_limits<double>::quiet_NaN()).has_value());

    const GeographicCoordinate beforeDateLine{0.0, 179.0};
    const GeographicCoordinate afterDateLine{0.0, -179.0};

    const auto dateLineDistance = GeographicDistance::distanceMeters(beforeDateLine, afterDateLine);

    CHECK(dateLineDistance.has_value());

    CHECK_NEAR(*dateLineDistance, 222390.16, 2.0);

    const auto dateLineMiddle = GeographicDistance::intermediatePoint(beforeDateLine, afterDateLine, 0.5);

    CHECK(dateLineMiddle.has_value());

    CHECK_NEAR(std::abs(dateLineMiddle->longitude()), 180.0, 1e-9);

    const GeographicCoordinate antipodalPoint{0.0, 180.0};

    CHECK(!GeographicDistance::intermediatePoint(origin, antipodalPoint, 0.5).has_value());

    return EXIT_SUCCESS;
}
