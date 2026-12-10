#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace deadnet::cli::collectors {


    enum class RouteAddressFamily {
        IPv4,
        IPv6
    };

    struct NetworkRoute {
        RouteAddressFamily family{RouteAddressFamily::IPv4};

        std::string destination{};

        std::uint8_t prefixLength{0};

        std::string gateway{};

        std::string interfaceName{};

        std::uint32_t metric{0};

        bool isDefault{false};

        bool isGateway{false};

        bool isUp{false};
    };

    class LinuxRouteCollector final {

        public:
            explicit LinuxRouteCollector(std::string ipv4RoutePath = "/proc/net/route", std::string ipv6RoutePath = "/proc/net/ipv6_route");

            [[nodiscard]] std::optional<std::vector<NetworkRoute>> collect() const;

            [[nodiscard]] static std::optional<std::vector<NetworkRoute>>parseIPv4Routes(std::string_view contents);

            [[nodiscard]] static std::optional<std::vector<NetworkRoute>>parseIPv6Routes(std::string_view contents);

            [[nodiscard]] static std::string_view toString( RouteAddressFamily family) noexcept;

        private:
          
            std::string ipv4RoutePath_;
            std::string ipv6RoutePath_;
    };

}