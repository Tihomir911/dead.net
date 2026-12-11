
#include "deadnet/cli/collectors/linux_route_collector.hpp"

#include <arpa/inet.h>

#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace deadnet::cli::collectors {

    namespace {

        template <typename T> [[nodiscard]] bool parseHex(std::string_view value, T& result) noexcept {


            if (value.empty()) {

                return false;

            }


            const auto [ptr, error] = std::from_chars(value.data(), value.data() + value.size(), result, 16);

            return error == std::errc{} && ptr == value.data() + value.size();
        }

        [[nodiscard]] std::string ipv4ToString(std::uint32_t address) {

            const auto first  = (address      ) & 0xFFU;
            const auto second = (address >>  8U) & 0xFFU;
            const auto third  = (address >> 16U) & 0xFFU;
            const auto fourth = (address >> 24U) & 0xFFU;

            return std::to_string(first) + "." + std::to_string(second) + "." + std::to_string(third) + "." + std::to_string(fourth);
        }

        [[nodiscard]] bool parseIPv4Prefix(std::uint32_t mask, std::uint8_t& prefix) noexcept {

            prefix = 0;
            bool zeroBitFound = false;

            for (unsigned int byteIndex = 0; byteIndex < 4; ++byteIndex) {

                const auto byte = static_cast<std::uint8_t>((mask >> (byteIndex * 8U)) & 0xFFU);

                for (int bit = 7; bit >= 0; --bit) {

                    const bool set = (byte & (1U << bit)) != 0;

                    if (set) {

                        if (zeroBitFound) {
    
                            return false;
    
                        }

                        ++prefix;
                    }
                    else {
                        zeroBitFound = true;
                    }
                }
            }

            return true;
        }

        [[nodiscard]] bool parseIPv6Address(std::string_view value, std::array<unsigned char, 16>& address) noexcept {

            if (value.size() != 32) {
    
                return false;
    
            }

            for (std::size_t i = 0; i < address.size(); ++i) {

                unsigned int byte = 0;

                if (!parseHex(value.substr(i * 2, 2), byte) || byte > 0xFFU) {
    
                    return false;
    
                }

                address[i] = static_cast<unsigned char>(byte);
            }

            return true;
        }

        [[nodiscard]] std::optional<std::string> ipv6ToString(const std::array<unsigned char, 16>& address) {

            std::array<char, INET6_ADDRSTRLEN> buffer{};

            if (inet_ntop(AF_INET6, address.data(), buffer.data(), buffer.size()) == nullptr) {
    
                return std::nullopt;
    
            }

            return std::string(buffer.data());
        }

        [[nodiscard]] bool readFile(const std::string& path, std::string& contents) {

            std::ifstream file(path);

            if (!file.is_open()) {
    
                return false;
    
            }

            std::ostringstream stream;
            stream << file.rdbuf();


            if (file.bad()) {

                return false;

            }

            contents = stream.str();
            return true;
        }

    } 


    LinuxRouteCollector::LinuxRouteCollector(std::string ipv4RoutePath, std::string ipv6RoutePath) : ipv4RoutePath_(std::move(ipv4RoutePath)), ipv6RoutePath_(std::move(ipv6RoutePath)) {}


    std::optional<std::vector<NetworkRoute>>LinuxRouteCollector::parseIPv4Routes(std::string_view contents) {

        std::vector<NetworkRoute> routes;
        std::istringstream input{std::string(contents)};

        std::string line;
        bool headerFound = false;

        const std::array<std::string, 11> expectedHeader{
    
            "Iface", "Destination", "Gateway", "Flags", "RefCnt", "Use", "Metric", "Mask", "MTU", "Window", "IRTT"
    
        };

        while (std::getline(input, line)) {

            if (line.empty()) {
    
                continue;
    
            }

            std::istringstream row(line);
            std::vector<std::string> fields;

            std::string field;


            while (row >> field) {

                fields.push_back(field);
        
            }


            if (fields.empty()) {

                continue;

            }


            if (!headerFound) {


                if (fields.size() != expectedHeader.size()) {

                    return std::nullopt;

                }


                for (std::size_t i = 0; i < expectedHeader.size(); ++i) {


                    if (fields[i] != expectedHeader[i]) {

                        return std::nullopt;

                    }

                }


                headerFound = true;

                continue;

            }


            if (fields.size() != 11 || fields[0].empty()) {

                return std::nullopt;

            }


            std::uint32_t destination = 0;

            std::uint32_t gateway = 0;

            std::uint32_t flags = 0;

            std::uint32_t metric = 0;

            std::uint32_t mask = 0;


            std::uint64_t refCount = 0;

            std::uint64_t use = 0;

            std::uint64_t mtu = 0;

            std::uint64_t window = 0;

            std::uint64_t irtt = 0;

            if (!parseHex(fields[1], destination) || !parseHex(fields[2], gateway) || !parseHex(fields[3], flags) || !parseHex(fields[4], refCount) || !parseHex(fields[5], use) || !parseHex(fields[6], metric) || !parseHex(fields[7], mask) || !parseHex(fields[8], mtu) || !parseHex(fields[9], window) || !parseHex(fields[10], irtt)) {

                return std::nullopt;
            }

            std::uint8_t prefixLength = 0;

            if (!parseIPv4Prefix(mask, prefixLength)) {
    
                return std::nullopt;
    
            }

            constexpr std::uint32_t routeUp = 0x1U;
            constexpr std::uint32_t routeGateway = 0x2U;

            NetworkRoute route{};

            route.family = RouteAddressFamily::IPv4;
            route.destination = ipv4ToString(destination);
            route.prefixLength = prefixLength;
            route.gateway = ipv4ToString(gateway);
            route.interfaceName = fields[0];
            route.metric = metric;

            route.isDefault = destination == 0 && prefixLength == 0;
            route.isGateway = (flags & routeGateway) != 0;
            route.isUp = (flags & routeUp) != 0;

            routes.push_back(std::move(route));
        }

        if (!headerFound) {
            
            return std::nullopt;
    
        }

        return routes;
    }


    std::optional<std::vector<NetworkRoute>>LinuxRouteCollector::parseIPv6Routes(std::string_view contents) {

        std::vector<NetworkRoute> routes;
        std::istringstream input{std::string(contents)};

        std::string line;

        constexpr std::uint32_t routeUp = 0x1U;
        constexpr std::uint32_t routeGateway = 0x2U;

        while (std::getline(input, line)) {

            if (line.empty()) {
    
                continue;
    
            }

            std::istringstream row(line);

            std::array<std::string, 10> fields{};

            for (auto& field : fields) {

                if (!(row >> field)) {
    
                    return std::nullopt;
    
                }
        
            }

            std::string extra;

            if (row >> extra) {
    
                return std::nullopt;
    
            }

            std::array<unsigned char, 16> destination{};
            std::array<unsigned char, 16> source{};
            std::array<unsigned char, 16> gateway{};

            if (!parseIPv6Address(fields[0], destination) || !parseIPv6Address(fields[2], source) || !parseIPv6Address(fields[4], gateway)) {

                return std::nullopt;
    
            }

            unsigned int prefix = 0;
            unsigned int sourcePrefix = 0;

            std::uint32_t metric = 0;
            std::uint32_t refCount = 0;
            std::uint32_t use = 0;
            std::uint32_t flags = 0;

            if (!parseHex(fields[1], prefix) || !parseHex(fields[3], sourcePrefix) || !parseHex(fields[5], metric) || !parseHex(fields[6], refCount) || !parseHex(fields[7], use) || !parseHex(fields[8], flags)) {

                return std::nullopt;

            }

            if (prefix > 128 || sourcePrefix > 128 || fields[9].empty()) {
    
                return std::nullopt;
            }

            const auto destinationString = ipv6ToString(destination);
            const auto gatewayString = ipv6ToString(gateway);

            if (!destinationString || !gatewayString) {
    
                return std::nullopt;
    
            }

            bool isZeroDestination = true;

            for (const auto byte : destination) {

                if (byte != 0) {
    
                    isZeroDestination = false;
    
                    break;
                }
            }

            NetworkRoute route{};

            route.family = RouteAddressFamily::IPv6;
            route.destination = *destinationString;
            route.prefixLength = static_cast<std::uint8_t>(prefix);
            route.gateway = *gatewayString;
            route.interfaceName = fields[9];
            route.metric = metric;

            route.isDefault = isZeroDestination && prefix == 0;
            route.isGateway = (flags & routeGateway) != 0;
            route.isUp = (flags & routeUp) != 0;

            routes.push_back(std::move(route));
        }

        return routes;
    }


    std::optional<std::vector<NetworkRoute>>LinuxRouteCollector::collect() const {

        std::string ipv4Contents;

        if (!readFile(ipv4RoutePath_, ipv4Contents)) {
    
            return std::nullopt;
        
        }

        auto ipv4Routes = parseIPv4Routes(ipv4Contents);

        if (!ipv4Routes) {
    
            return std::nullopt;
    
        }

        std::vector<NetworkRoute> routes = std::move(*ipv4Routes);

        std::error_code error;
        const bool ipv6Exists = std::filesystem::exists(ipv6RoutePath_, error);

        if (error) {
    
            return std::nullopt;
    
        }

        if (ipv6Exists) {


            std::string ipv6Contents;


            if (!readFile(ipv6RoutePath_, ipv6Contents)) {

                return std::nullopt;

            }


            auto ipv6Routes = parseIPv6Routes(ipv6Contents);


            if (!ipv6Routes) {

                return std::nullopt;

            }


            routes.insert(routes.end(), ipv6Routes->begin(), ipv6Routes->end());
        }

        return routes;
    }


    std::string_view LinuxRouteCollector::toString(RouteAddressFamily family) noexcept {

        switch (family) {

            case RouteAddressFamily::IPv4:
                return "IPv4";

            case RouteAddressFamily::IPv6:
                return "IPv6";
        }

        return "Unknown";
    }

}
