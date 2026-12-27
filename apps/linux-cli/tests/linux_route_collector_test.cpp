#include "deadnet/cli/collectors/linux_route_collector.hpp"

#include <iostream>
#include <string>

using namespace deadnet::cli::collectors;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "CHECK failed at " << __FILE__ << ':' << __LINE__ << ": " #condition << '\\n'; \
            return 1; \
        } \
    } while (false)

int main() {
    const std::string ipv4 =
        "Iface Destination Gateway Flags RefCnt Use Metric Mask MTU Window IRTT\\n"
        "enp3s0 00000000 0100A8C0 0003 0 0 50 00000000 0 0 0\\n"
        "enp3s0 0000A8C0 00000000 0001 0 0 0 00FFFFFF 0 0 0\\n";

    const auto routes4 = LinuxRouteCollector::parseIPv4Routes(ipv4);

    CHECK(routes4.has_value());
    CHECK(routes4->size() == 2);
    CHECK((*routes4)[0].destination == "0.0.0.0");
    CHECK((*routes4)[0].gateway == "192.168.0.1");
    CHECK((*routes4)[0].interfaceName == "enp3s0");
    CHECK((*routes4)[0].metric == 50);
    CHECK((*routes4)[0].isDefault);
    CHECK((*routes4)[0].isGateway);
    CHECK((*routes4)[0].isUp);
    CHECK((*routes4)[1].destination == "192.168.0.0");
    CHECK((*routes4)[1].prefixLength == 24);
    CHECK(!(*routes4)[1].isDefault);

    CHECK(!LinuxRouteCollector::parseIPv4Routes("invalid header\\n").has_value());

    const std::string zeroAddress = "00000000000000000000000000000000";
    const std::string ipv6 =
        zeroAddress + " 00 " + zeroAddress + " 00 " + zeroAddress +
        " 00000001 00000000 00000000 00000003 enp3s0\\n";

    const auto routes6 = LinuxRouteCollector::parseIPv6Routes(ipv6);

    CHECK(routes6.has_value());
    CHECK(routes6->size() == 1);
    CHECK((*routes6)[0].family == RouteAddressFamily::IPv6);
    CHECK((*routes6)[0].destination == "::");
    CHECK((*routes6)[0].prefixLength == 0);
    CHECK((*routes6)[0].isDefault);
    CHECK((*routes6)[0].isGateway);
    CHECK((*routes6)[0].isUp);
    CHECK((*routes6)[0].metric == 1);
    CHECK((*routes6)[0].interfaceName == "enp3s0");

    CHECK(!LinuxRouteCollector::parseIPv6Routes("invalid route\\n").has_value());
    CHECK(LinuxRouteCollector::toString(RouteAddressFamily::IPv4) == "IPv4");
    CHECK(LinuxRouteCollector::toString(RouteAddressFamily::IPv6) == "IPv6");

    std::cout << "All LinuxRouteCollector tests passed.\\n";
    return 0;
}
