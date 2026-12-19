#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace deadnet::cli::collectors {

    enum class DiagnosticStatus {

        Success,
        Timeout,
        Unavailable,
        NotConfigured,
        Error

    };

    struct ProbeStatistics {
    
        std::optional<double> minRttMs{};
        std::optional<double> averageRttMs{};
        std::optional<double> maxRttMs{};
        std::optional<double> jitterMs{};
    };

    struct NetworkProbeResult {

        DiagnosticStatus status{DiagnosticStatus::NotConfigured};

        std::string targetAddress{};

        std::size_t attempts{0};
        std::size_t received{0};

        std::optional<double> packetLossPercent{};
        ProbeStatistics statistics{};
    };

    struct DnsResolutionResult {
        DiagnosticStatus status{DiagnosticStatus::NotConfigured};

        std::string hostname{};
        std::vector<std::string> addresses{};

        std::optional<double> elapsedMs{};
    };

    struct NetworkDiagnosticsSnapshot {
    
        NetworkProbeResult gateway{};
        NetworkProbeResult target{};
        DnsResolutionResult dns{};

    };

    struct NetworkDiagnosticsOptions {
    
        std::size_t probeCount{4};

        std::chrono::milliseconds probeTimeout{1000};
        std::chrono::milliseconds probeInterval{250};
    
    };

    class LinuxNetworkDiagnostics final {

        public:

            explicit LinuxNetworkDiagnostics(NetworkDiagnosticsOptions options = {});

            [[nodiscard]] NetworkDiagnosticsSnapshot diagnose(const std::string& gatewayAddress, const std::string& targetAddress, const std::string& dnsHostname) const;

            [[nodiscard]] NetworkProbeResult probe(const std::string& targetAddress) const;

            [[nodiscard]] DnsResolutionResult resolve(const std::string& hostname) const;

            [[nodiscard]] static ProbeStatistics calculateStatistics(const std::vector<double>& rttSamples);

            [[nodiscard]] static double calculatePacketLoss(std::size_t attempts, std::size_t received) noexcept;

            [[nodiscard]] static const char* toString(DiagnosticStatus status) noexcept;

        private:
    
            NetworkDiagnosticsOptions options_;
    
    };

} 