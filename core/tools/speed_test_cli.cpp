
#include "deadnet/network/linux_network_probe.hpp"
#include "deadnet/network/speed_test.hpp"

#include <iomanip>
#include <iostream>

using namespace deadnet::network;

const char* getStageName(SpeedTestStage stage) {

    switch (stage) {
        case SpeedTestStage::Idle:      return "IDLE";
        case SpeedTestStage::Latency:   return "PING";
        case SpeedTestStage::Download:  return "DOWNLOAD";
        case SpeedTestStage::Upload:    return "UPLOAD";
        case SpeedTestStage::Completed: return "COMPLETED";
        case SpeedTestStage::Failed:    return "FAILED";
    }

    return "UNKNOWN";
}

int main() {

    LinuxNetworkProbe networkProbe;
    SpeedTest speedTest(networkProbe);

    SpeedTestConfig config;

    const SpeedTestResult result = speedTest.run(
        config,
        [](const SpeedTestProgress& progress) {

            std::cout << "PROGRESS\t" << getStageName(progress.stage) << '\t' << std::fixed << std::setprecision(1) << progress.progressPercent << '\t' << progress.transferredBytes << '\t' << progress.totalBytes << '\t' << progress.serverName << '\n' << std::flush;
        
        }
    );

    std::cout << "RESULT\t" << (result.success ? "SUCCESS" : "FAILED") << '\n';

    std::cout << "DOWNLOAD\t" << result.downloadMbps << '\n';
    std::cout << "UPLOAD\t" << result.uploadMbps << '\n';
    std::cout << "PING\t" << result.latencyMs << '\n';
    std::cout << "JITTER\t" << result.jitterMs << '\n';
    std::cout << "LOSS\t" << result.packetLossPercent << '\n';
    std::cout << "DURATION\t" << result.durationMs << '\n';
    std::cout << "SERVER\t" << result.server << '\n';
    std::cout << "ERROR\t" << result.error << '\n';

    return result.success ? 0 : 1;
}
