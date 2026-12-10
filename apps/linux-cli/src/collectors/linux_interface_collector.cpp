#include "deadnet/cli/collectors/linux_interface_collector.hpp"

#include <algorithm>
#include <array>
#include <arpa/inet.h>
#include <charconv>
#include <cctype>
#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ifaddrs.h>
#include <memory>
#include <net/if.h>
#include <net/if_arp.h>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace deadnet::cli::collectors {

    namespace {

        struct IfAddrsDeleter {
            
            void operator()(ifaddrs* interfaces) const noexcept {
                
                if (interfaces != nullptr) {
                    freeifaddrs(interfaces);
                }
            }
        };

        using IfAddrsPtr = std::unique_ptr<ifaddrs, IfAddrsDeleter>;

        std::string_view trim(std::string_view value) noexcept {
        
            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
                value.remove_prefix(1);
            }

            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
                value.remove_suffix(1);
            }

            return value;
        }

        std::optional<std::string> readTextFile(const std::filesystem::path& path) {

            std::ifstream file(path);

            if (!file) {
        
                return std::nullopt;
            }

            std::string value;

            if (!std::getline(file, value)) {

                return std::nullopt;

            }

            return std::string(trim(value));
        }

        std::optional<std::uint32_t> parseUnsigned(std::string_view value) noexcept {
    
            value = trim(value);

            if (value.empty()) {
    
                return std::nullopt;
            }

            std::uint32_t result{0};

            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);

            if (error != std::errc{} || end != value.data() + value.size()) {
        
                return std::nullopt;
            }

            return result;
        }

        std::optional<std::uint32_t> readUnsignedFile(const std::filesystem::path& path) {
    
            const auto contents = readTextFile(path);

            if (!contents.has_value()) {
        
                return std::nullopt;
    
            }

            return parseUnsigned(*contents);
        }

        void addUniqueAddress(std::vector<std::string>& addresses, std::string address) {
    
            const auto existing = std::find( addresses.begin(), addresses.end(), address);

            if (existing == addresses.end()) {
        
                addresses.push_back(std::move(address));
    
            }
        }

        InterfaceKind detectInterfaceKind(const std::filesystem::path& interfacePath, std::string_view interfaceName) {
    
            if (interfaceName == "lo") {
    
                return InterfaceKind::Loopback;
    
            }

            std::error_code error;

            const bool wireless = std::filesystem::exists(interfacePath / "wireless", error);

            if (!error && wireless) {

                return InterfaceKind::Wireless;

            }

            const auto type = readUnsignedFile(interfacePath / "type");

            if (!type.has_value()) {

                return InterfaceKind::Unknown;

            }

            if (*type == ARPHRD_LOOPBACK) {

                return InterfaceKind::Loopback;

            }

            if (*type == ARPHRD_ETHER) {

                return InterfaceKind::Ethernet;

            }

            return InterfaceKind::Unknown;
        }

        void collectInterfaceAddresses(NetworkInterfaceInfo& info, const ifaddrs* interfaces) {
        
            bool flagsFound = false;

            for (const ifaddrs* current = interfaces; current != nullptr; current = current->ifa_next) {

                if (current->ifa_name == nullptr || info.name != current->ifa_name) {
                    continue;
                }

                if (!flagsFound) {
                    info.isUp = (current->ifa_flags & IFF_UP) != 0;
                    info.isRunning = (current->ifa_flags & IFF_RUNNING) != 0;
                    flagsFound = true;
                }

                if (current->ifa_addr == nullptr) {
                    continue;
                }

                std::array<char, INET6_ADDRSTRLEN> buffer{};

                if (current->ifa_addr->sa_family == AF_INET) {
            
                    const auto* address = reinterpret_cast<const sockaddr_in*>(current->ifa_addr);

                    if (inet_ntop(AF_INET, &address->sin_addr, buffer.data(), static_cast<socklen_t>(buffer.size())) != nullptr) {

                        addUniqueAddress(info.ipv4Addresses, std::string(buffer.data()));
                    }
                
                } else if (current->ifa_addr->sa_family == AF_INET6) {
                    const auto* address = reinterpret_cast<const sockaddr_in6*>(current->ifa_addr);

                    if (inet_ntop(AF_INET6,&address->sin6_addr, buffer.data(), static_cast<socklen_t>(buffer.size())) != nullptr) {

                        addUniqueAddress(info.ipv6Addresses, std::string(buffer.data()));
                    }
                }
            }

    
            if (!flagsFound) {
                info.isUp = info.state == "up";
                info.isRunning = info.state == "up";
            }
        }

    }

    LinuxInterfaceCollector::LinuxInterfaceCollector(std::string sysClassNetPath) : sysClassNetPath_(std::move(sysClassNetPath)) {}

    std::optional<std::vector<NetworkInterfaceInfo>>LinuxInterfaceCollector::collect() const {

        ifaddrs* rawInterfaces = nullptr;

        if (getifaddrs(&rawInterfaces) == -1) {
    
            return std::nullopt;
    
        }

        const IfAddrsPtr interfaces(rawInterfaces);

        std::error_code iterationError;

        std::filesystem::directory_iterator iterator(sysClassNetPath_, iterationError);

        if (iterationError) {
    
            return std::nullopt;
    
        }

        const std::filesystem::directory_iterator end;

        std::vector<NetworkInterfaceInfo> result;

        while (iterator != end) {
            const std::filesystem::directory_entry entry = *iterator;

            std::error_code statusError;

            if (entry.is_directory(statusError) && !statusError) {
                
                const std::filesystem::path interfacePath = entry.path();

                NetworkInterfaceInfo info{};

                info.name = interfacePath.filename().string();

                info.kind = detectInterfaceKind(interfacePath, info.name);

                if (const auto mac = readTextFile(interfacePath / "address")) {
                
                    info.macAddress = *mac;
            
                }

                if (const auto state = readTextFile(interfacePath / "operstate")) {
            
                    info.state = *state;
            
                }

                if (const auto mtu = readUnsignedFile(interfacePath / "mtu")) {
             
                    info.mtu = *mtu;
            
                }

                if (const auto speed = readUnsignedFile(interfacePath / "speed")) {
                    
                    if (*speed > 0) {
                
                        info.speedMbps = *speed;
                
                    }
                }   

                collectInterfaceAddresses(info, interfaces.get());

                result.push_back(std::move(info));
            }

            iterator.increment(iterationError);

            if (iterationError) {
            
                return std::nullopt;
        
            }
        }

        std::sort(result.begin(), result.end(), [](const NetworkInterfaceInfo& lhs, const NetworkInterfaceInfo& rhs) {return lhs.name < rhs.name;});

        return result;
    }

    std::string_view LinuxInterfaceCollector::toString(InterfaceKind kind) noexcept {
        switch (kind) {
            case InterfaceKind::Unknown:
                return "Unknown";

            case InterfaceKind::Loopback:
                return "Loopback";

            case InterfaceKind::Ethernet:
                return "Ethernet";

            case InterfaceKind::Wireless:
                return "Wireless";
        }

        return "Unknown";
    }

} 