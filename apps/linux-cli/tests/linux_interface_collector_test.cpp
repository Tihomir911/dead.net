#include "deadnet/cli/collectors/linux_interface_collector.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

using namespace deadnet::cli::collectors;

#define CHECK(condition) \
    do { \
        if (!(condition)) {  \
            std::cerr << "CHECK failed at " << __FILE__ << ':' << __LINE__ << ": " #condition << '\n'; \
            return 1;\
        } \
    } while (false)

class TemporaryDirectory final {
    public:
        explicit TemporaryDirectory(std::filesystem::path path)
            : path_(std::move(path)) {
        }

        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path_, error);
        }

        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return path_;
        }

    private:
        std::filesystem::path path_;
};

bool writeTextFile(const std::filesystem::path& path, std::string_view contents) {

    std::ofstream file(path);

    if (!file) {
        return false;
    }

    file << contents << '\n';

    return file.good();
}

bool createInterfaceFixture( const std::filesystem::path& root, std::string_view name, std::string_view mac, std::string_view state, std::string_view mtu, std::string_view speed, std::string_view type, bool wireless = false) {
   
    const auto interfacePath = root / std::string(name);

    std::error_code error;

    std::filesystem::create_directories(interfacePath, error);

    if (error) {
        return false;
    }

    if (!writeTextFile(interfacePath / "address", mac) || !writeTextFile(interfacePath / "operstate", state) || !writeTextFile(interfacePath / "mtu", mtu) || !writeTextFile(interfacePath / "speed", speed) || !writeTextFile(interfacePath / "type", type)) {
        return false;
    }

    if (wireless) {
        std::filesystem::create_directories(interfacePath / "wireless", error);

        if (error) {
            return false;
        }
    }

    return true;
}

const NetworkInterfaceInfo* findInterface(const std::vector<NetworkInterfaceInfo>& interfaces, std::string_view name) {
    const auto iterator = std::find_if(
        interfaces.begin(),
        interfaces.end(),
        [name](const NetworkInterfaceInfo& info) {
            return info.name == name;
        }
    );

    if (iterator == interfaces.end()) {
        return nullptr;
    }

    return &(*iterator);
}

int main() {

    const auto temporaryPath = std::filesystem::temp_directory_path() / ("deadnet_linux_interface_collector_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    TemporaryDirectory temporaryDirectory(temporaryPath);

    CHECK(std::filesystem::create_directories(temporaryDirectory.path()));

    const auto& root = temporaryDirectory.path();

    CHECK(createInterfaceFixture(root, "deadnet-eth0", "02:00:00:00:00:01", "up", "1500", "1000", "1"));

    CHECK(createInterfaceFixture(root, "deadnet-wlan0", "02:00:00:00:00:02", "down", "1400", "-1", "1", true));

    CHECK(createInterfaceFixture(root, "deadnet-unknown0", "02:00:00:00:00:03", "down", "1500", "-1", "999"));

    CHECK(createInterfaceFixture(root, "lo", "00:00:00:00:00:00", "unknown", "65536", "-1", "772"));

    std::error_code directoryError;

    std::filesystem::create_directories(root / "deadnet-incomplete0", directoryError);

    CHECK(!directoryError);

    LinuxInterfaceCollector collector(root.string());

    const auto collected = collector.collect();

    CHECK(collected.has_value());
    CHECK(collected->size() == 5);

    CHECK(std::is_sorted(collected->begin(), collected->end(), [](const NetworkInterfaceInfo& lhs,const NetworkInterfaceInfo& rhs) { return lhs.name < rhs.name;}));

    const auto* ethernet = findInterface(*collected, "deadnet-eth0");

    CHECK(ethernet != nullptr);
    CHECK(ethernet->kind == InterfaceKind::Ethernet);
    CHECK(ethernet->macAddress == "02:00:00:00:00:01");
    CHECK(ethernet->state == "up");
    CHECK(ethernet->mtu == 1500);
    CHECK(ethernet->speedMbps.has_value());
    CHECK(*ethernet->speedMbps == 1000);
    CHECK(ethernet->isUp);
    CHECK(ethernet->isRunning);

    const auto* wireless = findInterface(*collected, "deadnet-wlan0");

    CHECK(wireless != nullptr);
    CHECK(wireless->kind == InterfaceKind::Wireless);
    CHECK(wireless->macAddress == "02:00:00:00:00:02");
    CHECK(wireless->state == "down");
    CHECK(wireless->mtu == 1400);
    CHECK(!wireless->speedMbps.has_value());
    CHECK(!wireless->isUp);
    CHECK(!wireless->isRunning);

    const auto* unknown = findInterface( *collected, "deadnet-unknown0");

    CHECK(unknown != nullptr);
    CHECK(unknown->kind == InterfaceKind::Unknown);
    CHECK(unknown->state == "down");
    CHECK(!unknown->speedMbps.has_value());

    const auto* loopback = findInterface(*collected, "lo");

    CHECK(loopback != nullptr);
    CHECK(loopback->kind == InterfaceKind::Loopback);
    CHECK(loopback->mtu == 65536);

    CHECK(std::find(loopback->ipv4Addresses.begin(), loopback->ipv4Addresses.end(),"127.0.0.1") != loopback->ipv4Addresses.end());

    const std::set<std::string> uniqueIPv4(loopback->ipv4Addresses.begin(), loopback->ipv4Addresses.end());

    const std::set<std::string> uniqueIPv6(loopback->ipv6Addresses.begin(), loopback->ipv6Addresses.end());

    CHECK(uniqueIPv4.size() == loopback->ipv4Addresses.size());
    CHECK(uniqueIPv6.size() == loopback->ipv6Addresses.size());

    const auto* incomplete = findInterface(*collected, "deadnet-incomplete0");

    CHECK(incomplete != nullptr);
    CHECK(incomplete->kind == InterfaceKind::Unknown);
    CHECK(incomplete->macAddress.empty());
    CHECK(incomplete->state.empty());
    CHECK(incomplete->mtu == 0);
    CHECK(!incomplete->speedMbps.has_value());
    CHECK(!incomplete->isUp);
    CHECK(!incomplete->isRunning);

    CHECK(LinuxInterfaceCollector::toString(InterfaceKind::Unknown) == "Unknown");

    CHECK(LinuxInterfaceCollector::toString(InterfaceKind::Loopback) == "Loopback");

    CHECK(LinuxInterfaceCollector::toString( InterfaceKind::Ethernet) == "Ethernet");

    CHECK(LinuxInterfaceCollector::toString(InterfaceKind::Wireless) == "Wireless");

    CHECK(LinuxInterfaceCollector::toString(static_cast<InterfaceKind>(999)) == "Unknown");

    LinuxInterfaceCollector missingCollector((root / "nonexistent").string());

    CHECK(!missingCollector.collect().has_value());

    const auto emptyPath = root / "empty";

    CHECK(std::filesystem::create_directories(emptyPath));

    LinuxInterfaceCollector emptyCollector(emptyPath.string());

    const auto emptyResult = emptyCollector.collect();

    CHECK(emptyResult.has_value());
    CHECK(emptyResult->empty());


    std::cout << "All LinuxInterfaceCollector tests passed.\n";

    return 0;
}