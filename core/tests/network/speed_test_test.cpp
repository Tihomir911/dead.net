
#include "deadnet/network/speed_test.hpp"
#include "mock_network_probe.hpp"

#include <cstdlib>
#include <iostream>

using namespace deadnet::network;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            std::cerr << "Test failed: " #condition           \
                      << "\nFile: " << __FILE__               \
                      << "\nLine: " << __LINE__ << '\n';       \
            return EXIT_FAILURE;                              \
        }                                                     \
    } while (false)

int main() {

    MockNetworkProbe networkProbe;

    SpeedTest speedTest(networkProbe);

    SpeedTestConfig config{};

    config.servers.clear();

    const SpeedTestResult emptyServerResult = speedTest.run(config);

    CHECK(!emptyServerResult.success);

    CHECK(emptyServerResult.error == "No speed-test servers configured");

    config = SpeedTestConfig{};
    config.downloadBytes = 0;

    const SpeedTestResult invalidDownloadResult = speedTest.run(config);

    CHECK(!invalidDownloadResult.success);

    CHECK(invalidDownloadResult.error == "Invalid transfer size");

    config = SpeedTestConfig{};
    config.uploadBytes = 0;

    const SpeedTestResult invalidUploadResult = speedTest.run(config);

    CHECK(!invalidUploadResult.success);

    CHECK(invalidUploadResult.error == "Invalid transfer size");

    config = SpeedTestConfig{};
    config.timeoutSeconds = 0;

    const SpeedTestResult invalidTimeoutResult = speedTest.run(config);

    CHECK(!invalidTimeoutResult.success);

    CHECK(invalidTimeoutResult.error == "Invalid timeout configuration");

    return EXIT_SUCCESS;
}
