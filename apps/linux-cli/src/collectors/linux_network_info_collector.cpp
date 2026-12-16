#include "deadnet/cli/collectors/linux_network_info_collector.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include <unistd.h>

namespace deadnet::cli::collectors {

    namespace {

    [[nodiscard]] bool isLocalStubAddress(std::string_view address) noexcept {

        return address == "127.0.0.53" || address == "127.0.0.54" || address == "::1";

    }


    [[nodiscard]] bool isValidDnsAddress(std::string_view address) noexcept {

            if (address.empty()) {

                return false;

            }


            return std::none_of(

                address.begin(),
                address.end(),
                [](char character) {
                
                    return character == ' '
                        || character == '\t'
                        || character == '\r'
                        || character == '\n'
                        || character == '#'
                        || character == ';';
            
                }
            );
        }

    }

    LinuxNetworkInfoCollector::LinuxNetworkInfoCollector(std::string sysClassNetPath, std::string ipv4RoutePath, std::string ipv6RoutePath, std::string resolvConfPath) : interfaceCollector_(std::move(sysClassNetPath)), routeCollector_( std::move(ipv4RoutePath), std::move(ipv6RoutePath)), resolvConfPath_(std::move(resolvConfPath)) {}

    std::optional<NetworkInfoSnapshot>LinuxNetworkInfoCollector::collect() const {
    
        const auto interfaces = interfaceCollector_.collect();

        if (!interfaces.has_value()) {

            return std::nullopt;

        }

        const auto routes = routeCollector_.collect();

        if (!routes.has_value()) {

            return std::nullopt;
        }

        NetworkInfoSnapshot snapshot{};

        snapshot.hostname = collectHostname();
        snapshot.interfaces = *interfaces;

        std::copy_if(routes->begin(), routes->end(), std::back_inserter(snapshot.gateways), [](const NetworkRoute& route) {return route.isDefault && route.isGateway;});

        const auto dnsServers = collectDnsServers();

        if (dnsServers.has_value()) {

            snapshot.dnsServers = *dnsServers;

        }

        return snapshot;
    }

    std::vector<DnsServerInfo>LinuxNetworkInfoCollector::parseDnsServers(std::string_view contents) {

        std::vector<DnsServerInfo> servers{};

        std::istringstream input{std::string(contents)};
        std::string line{};

        while (std::getline(input, line)) {

            std::istringstream row{line};

            std::string directive{};
            std::string address{};

            if (!(row >> directive >> address)) {

                continue;

            }

            if (directive != "nameserver") {

                continue;

            }

            if (!isValidDnsAddress(address)) {

                continue;

            }

            const auto duplicate = std::find_if(servers.begin(), servers.end(), [&address](const DnsServerInfo& server) {return server.address == address;});

            if (duplicate != servers.end()) {

                continue;

            }

            servers.push_back({address, isLocalStubAddress(address)});
        }

        return servers;
    }

    std::string LinuxNetworkInfoCollector::collectHostname() {

        char hostname[256]{};

        if (gethostname(hostname, sizeof(hostname)) != 0) {

            return {};

        }

        hostname[sizeof(hostname) - 1] = '\0';

        return hostname;
    }

    std::optional<std::vector<DnsServerInfo>>LinuxNetworkInfoCollector::collectDnsServers() const {

        std::ifstream file(resolvConfPath_);

        if (!file.is_open()) {

            return std::nullopt;

        }

        std::ostringstream contents{};
        contents << file.rdbuf();

        if (file.bad()) {

            return std::nullopt;

        }

        return parseDnsServers(contents.str());
    }

}