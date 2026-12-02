#include "deadnet/network/speed_test.hpp"
#include "mock_network_probe.hpp"

#include <cassert>

using namespace deadnet::network;

int main() {

    MockNetworkProbe networkProbe;

    SpeedTest speedTest(networkProbe);

    SpeedTestConfig config{};

    config.servers.clear();

    const SpeedTestResult emptyServerResult = speedTest.run(config);

    assert(!emptyServerResult.success);

    assert(emptyServerResult.error == "No speed-test servers configured");

        config = SpeedTestConfig{};

    config.downloadBytes = 0;

    const SpeedTestResult invalidDownloadResult = speedTest.run(config);

    assert(!invalidDownloadResult.success);

    assert(invalidDownloadResult.error == "Invalid transfer size");

        config = SpeedTestConfig{};

    config.uploadBytes = 0;

    const SpeedTestResult invalidUploadResult = speedTest.run(config);

    assert(!invalidUploadResult.success);

    assert(invalidUploadResult.error == "Invalid transfer size");

        config = SpeedTestConfig{};

    config.timeoutSeconds = 0;

    const SpeedTestResult invalidTimeoutResult = speedTest.run(config);

    assert(!invalidTimeoutResult.success);

    assert(invalidTimeoutResult.error == "Invalid timeout configuration");

    return 0;
}
