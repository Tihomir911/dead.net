#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace deadnet::cli::collectors {

enum class InterfaceKind {
    Unknown,
    Loopback,
    Ethernet,
    Wireless
};

struct NetworkInterfaceInfo {
    std::string name{};

    InterfaceKind kind{InterfaceKind::Unknown};

    std::string macAddress{};
    std::string state{};

    std::vector<std::string> ipv4Addresses{};
    std::vector<std::string> ipv6Addresses{};

    std::uint32_t mtu{0};

    std::optional<std::uint32_t> speedMbps{};

    bool isUp{false};
    bool isRunning{false};
};

class LinuxInterfaceCollector final {
    public:
        explicit LinuxInterfaceCollector(std::string sysClassNetPath = "/sys/class/net");

        [[nodiscard]] std::optional<std::vector<NetworkInterfaceInfo>> collect() const;

        [[nodiscard]] static std::string_view toString(InterfaceKind kind) noexcept;

    private:
        std::string sysClassNetPath_;
    };

}