#pragma once

#include "deadnet/cli/collectors/linux_interface_collector.hpp"
#include "deadnet/cli/collectors/linux_route_collector.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace deadnet::cli::collectors {

    struct DnsServerInfo {
        std::string address{};
        bool isLocalStub{false};
    };

    struct NetworkInfoSnapshot {
        std::string hostname{};

        std::vector<NetworkInterfaceInfo> interfaces{};
        std::vector<NetworkRoute> gateways{};
        std::vector<DnsServerInfo> dnsServers{};
    };

class LinuxNetworkInfoCollector final {
   
    public:
        explicit LinuxNetworkInfoCollector(std::string sysClassNetPath = "/sys/class/net", std::string ipv4RoutePath = "/proc/net/route", std::string ipv6RoutePath = "/proc/net/ipv6_route", std::string resolvConfPath = "/etc/resolv.conf");

        [[nodiscard]] std::optional<NetworkInfoSnapshot> collect() const;

        [[nodiscard]] static std::vector<DnsServerInfo> parseDnsServers(std::string_view contents);

    private:
        
        [[nodiscard]] static std::string collectHostname();

        [[nodiscard]] std::optional<std::vector<DnsServerInfo>>collectDnsServers() const;

        LinuxInterfaceCollector interfaceCollector_;
        LinuxRouteCollector routeCollector_;
        std::string resolvConfPath_;
    };

}