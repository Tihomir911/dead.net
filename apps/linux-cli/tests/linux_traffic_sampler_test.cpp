#include "deadnet/cli/collectors/linux_traffic_sampler.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

using namespace deadnet::cli::collectors;

#define CHECK(condition)\
    do {\
        if (!(condition)) {\
            std::cerr << "CHECK failed at " << __FILE__ << ':' << __LINE__ << ": " #condition << '\n';\
            return 1;\
        }\
    } while (false)


constexpr std::string_view HEADER ="Inter-| Receive | Transmit\n" " face |bytes packets errs drop fifo frame compressed multicast" "|bytes packets errs drop fifo colls carrier compressed\n";

std::string makeFixture(
    
    std::uint64_t rxBytes, std::uint64_t rxPackets, std::uint64_t txBytes, std::uint64_t txPackets) {
    return std::string(HEADER) + "    lo: 100 1 0 0 0 0 0 0 200 2 0 0 0 0 0 0\n" " enp4s0: " + std::to_string(rxBytes) + " " + std::to_string(rxPackets) + " 0 0 0 0 0 0 " + std::to_string(txBytes) + " " + std::to_string(txPackets) + " 0 0 0 0 0 0\n";

}

std::string makeFixtureWithoutEnp4s0() {
    return std::string(HEADER) + "    lo: 100 1 0 0 0 0 0 0 200 2 0 0 0 0 0 0\n";
}

bool writeFile(const std::filesystem::path& path, std::string_view contents) {
    std::ofstream file(path, std::ios::out | std::ios::trunc);

    if (!file) {
        return false;
    }

    file << contents;
    return file.good();
}

bool approximatelyEqual(double lhs, double rhs) {
    return std::abs(lhs - rhs) <= 1e-9;
}

int main() {

    const std::string validContents = makeFixture(1000, 10, 2000, 20);

    const auto parsed = LinuxTrafficSampler::parseCounters(validContents, "enp4s0");

    CHECK(parsed.has_value());
    CHECK(parsed->rxBytes == 1000);
    CHECK(parsed->rxPackets == 10);
    CHECK(parsed->txBytes == 2000);
    CHECK(parsed->txPackets == 20);

    CHECK(!LinuxTrafficSampler::parseCounters(validContents, "nonexistent").has_value());

    CHECK(!LinuxTrafficSampler::parseCounters(validContents, "").has_value());

    CHECK(!LinuxTrafficSampler::parseCounters("enp4s0: 100 10 0\n", "enp4s0").has_value());

    CHECK(!LinuxTrafficSampler::parseCounters("enp4s0: -1 10 0 0 0 0 0 0 200 20 0 0 0 0 0 0", "enp4s0").has_value());

    CHECK(!LinuxTrafficSampler::parseCounters("enp4s0: 18446744073709551616 10 0 0 0 0 0 0 " "200 20 0 0 0 0 0 0", "enp4s0").has_value());

    CHECK(!LinuxTrafficSampler::parseCounters( "enp4s0: 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17", "enp4s0").has_value());

    TrafficCounters previous{};
    previous.rxBytes = 1000;
    previous.rxPackets = 10;
    previous.txBytes = 2000;
    previous.txPackets = 20;

    TrafficCounters current{};
    current.rxBytes = 5000;
    current.rxPackets = 30;
    current.txBytes = 6000;
    current.txPackets = 40;

    const TrafficRate rate = LinuxTrafficSampler::calculateRate(previous, current, std::chrono::duration<double>{2.0});

    CHECK(approximatelyEqual(rate.rxBytesPerSecond, 2000.0));
    CHECK(approximatelyEqual(rate.txBytesPerSecond, 2000.0));
    CHECK(approximatelyEqual(rate.rxPacketsPerSecond, 10.0));
    CHECK(approximatelyEqual(rate.txPacketsPerSecond, 10.0));

    const TrafficRate zeroElapsedRate = LinuxTrafficSampler::calculateRate(previous, current, std::chrono::duration<double>{0.0});

    CHECK(approximatelyEqual(zeroElapsedRate.rxBytesPerSecond, 0.0));
    CHECK(approximatelyEqual(zeroElapsedRate.txBytesPerSecond, 0.0));

    const TrafficRate negativeElapsedRate = LinuxTrafficSampler::calculateRate(previous, current, std::chrono::duration<double>{-1.0});

    CHECK(approximatelyEqual(negativeElapsedRate.rxBytesPerSecond, 0.0));
    CHECK(approximatelyEqual(negativeElapsedRate.txBytesPerSecond, 0.0));

    TrafficCounters resetPrevious{};
    resetPrevious.rxBytes = 5000;
    resetPrevious.txBytes = 6000;

    TrafficCounters resetCurrent{};
    resetCurrent.rxBytes = 1000;
    resetCurrent.txBytes = 7000;

    const TrafficRate resetRate = LinuxTrafficSampler::calculateRate(resetPrevious, resetCurrent, std::chrono::duration<double>{1.0});

    CHECK(approximatelyEqual(resetRate.rxBytesPerSecond, 0.0));
    CHECK(approximatelyEqual(resetRate.txBytesPerSecond, 1000.0));

    const auto temporaryPath = std::filesystem::temp_directory_path() / ("deadnet_linux_traffic_sampler_test_" + std::to_string(TrafficClock::now().time_since_epoch().count()) + ".txt");

    CHECK(writeFile(temporaryPath, makeFixture(1000, 10, 2000, 20)));

    LinuxTrafficSampler sampler(temporaryPath.string());

    const auto startTime = TrafficClock::time_point{} + std::chrono::seconds{100};

    const auto firstSnapshot = sampler.sample("enp4s0", startTime);

    CHECK(firstSnapshot.has_value());
    CHECK(firstSnapshot->interfaceName == "enp4s0");
    CHECK(firstSnapshot->counters.rxBytes == 1000);
    CHECK(!firstSnapshot->rateAvailable);

    CHECK(writeFile(temporaryPath, makeFixture(5000, 30, 6000, 40)));

    const auto secondSnapshot = sampler.sample("enp4s0", startTime + std::chrono::seconds{2});

    CHECK(secondSnapshot.has_value());
    CHECK(secondSnapshot->rateAvailable);
    CHECK(approximatelyEqual(secondSnapshot->rate.rxBytesPerSecond, 2000.0));
    CHECK(approximatelyEqual(secondSnapshot->rate.txBytesPerSecond, 2000.0));

    LinuxTrafficSampler missingInterfaceSampler(temporaryPath.string());

    CHECK(writeFile(temporaryPath, makeFixture(1000, 10, 2000, 20)));

    const auto baseline = missingInterfaceSampler.sample("enp4s0", startTime);

    CHECK(baseline.has_value());
    CHECK(!baseline->rateAvailable);

    CHECK(writeFile(temporaryPath, makeFixtureWithoutEnp4s0()));

    const auto missingInterface = missingInterfaceSampler.sample("enp4s0", startTime + std::chrono::seconds{1});

    CHECK(!missingInterface.has_value());

    CHECK(writeFile(temporaryPath, makeFixture(5000, 30, 6000, 40)));

    const auto recoveredSnapshot = missingInterfaceSampler.sample("enp4s0", startTime + std::chrono::seconds{4});

    CHECK(recoveredSnapshot.has_value());
    CHECK(recoveredSnapshot->rateAvailable);
    CHECK(approximatelyEqual(recoveredSnapshot->rate.rxBytesPerSecond, 1000.0));

    LinuxTrafficSampler interfaceSampler(temporaryPath.string());

    CHECK(writeFile(temporaryPath, makeFixture(1000, 10, 2000, 20)));

    const auto ethernetSnapshot = interfaceSampler.sample("enp4s0", startTime);

    CHECK(ethernetSnapshot.has_value());
    CHECK(!ethernetSnapshot->rateAvailable);

    const auto loopbackSnapshot = interfaceSampler.sample("lo", startTime + std::chrono::seconds{1});

    CHECK(loopbackSnapshot.has_value());
    CHECK(loopbackSnapshot->interfaceName == "lo");
    CHECK(!loopbackSnapshot->rateAvailable);

    const auto nextLoopbackSnapshot = interfaceSampler.sample("lo", startTime + std::chrono::seconds{2});

    CHECK(nextLoopbackSnapshot.has_value());
    CHECK(nextLoopbackSnapshot->rateAvailable);

    LinuxTrafficSampler resetSampler(temporaryPath.string());

    const auto beforeReset = resetSampler.sample("enp4s0", startTime);

    CHECK(beforeReset.has_value());

    resetSampler.reset();

    const auto afterReset = resetSampler.sample("enp4s0", startTime + std::chrono::seconds{1});

    CHECK(afterReset.has_value());
    CHECK(!afterReset->rateAvailable);

    CHECK(!sampler.sample("").has_value());

    const std::string missingPath = temporaryPath.string() + ".missing";

    LinuxTrafficSampler missingFileSampler(missingPath);

    CHECK(!missingFileSampler.sample("enp4s0").has_value());

    std::error_code cleanupError;
    std::filesystem::remove(temporaryPath, cleanupError);

    CHECK(!cleanupError);

    std::cout << "All LinuxTrafficSampler tests passed.\n";

    return 0;
}