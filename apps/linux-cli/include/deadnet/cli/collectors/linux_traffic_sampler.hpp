
#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace deadnet::cli::collectors {

    using TrafficClock = std::chrono::steady_clock;

    struct TrafficCounters {

        std::uint64_t rxBytes{0};
        std::uint64_t rxPackets{0};
        std::uint64_t rxErrors{0};
        std::uint64_t rxDropped{0};

        std::uint64_t txBytes{0};
        std::uint64_t txPackets{0};
        std::uint64_t txErrors{0};
        std::uint64_t txDropped{0};
    };

    struct TrafficRate {

        double rxBytesPerSecond{0.0};
        double txBytesPerSecond{0.0};

        double rxPacketsPerSecond{0.0};
        double txPacketsPerSecond{0.0};
    };

    struct TrafficSnapshot {

        std::string interfaceName{};

        TrafficCounters counters{};

        TrafficRate rate{};

        TrafficClock::time_point sampledAt{};

        bool rateAvailable{false};
    };

    class LinuxTrafficSampler final {

        public:

            explicit LinuxTrafficSampler( std::string procNetDevPath = "/proc/net/dev");

            [[nodiscard]] std::optional<TrafficSnapshot> sample( std::string_view interfaceName, TrafficClock::time_point sampledAt = TrafficClock::now());

            void reset() noexcept;

            [[nodiscard]] static std::optional<TrafficCounters> parseCounters( std::string_view contents, std::string_view interfaceName);

            [[nodiscard]] static TrafficRate calculateRate(const TrafficCounters& previous, const TrafficCounters& current, std::chrono::duration<double> elapsed) noexcept;

        private:

            std::string procNetDevPath_;

            std::string previousInterfaceName_{};

            std::optional<TrafficCounters> previousCounters_{};

            TrafficClock::time_point previousSampleAt_{};
            
    };

}
