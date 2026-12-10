
#include "deadnet/cli/collectors/linux_traffic_sampler.hpp"

#include <array>
#include <charconv>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>

namespace deadnet::cli::collectors {

    namespace {

        constexpr std::size_t NET_DEV_FIELD_COUNT = 16;

        std::string_view trim(std::string_view value) noexcept {

            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {

                value.remove_prefix(1);
            }

            while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {

                value.remove_suffix(1);
            }

            return value;
        }

        bool readUnsigned(std::string_view& input, std::uint64_t& value) noexcept {

            input = trim(input);

            if (input.empty()) {
                return false;
            }

            std::size_t tokenLength = 0;

            while (tokenLength < input.size() && !std::isspace(static_cast<unsigned char>(input[tokenLength]))) {

                ++tokenLength;
            }

            const std::string_view token = input.substr(0, tokenLength);

            const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);

            if (error != std::errc{} || end != token.data() + token.size()) {

                return false;
            }

            input.remove_prefix(tokenLength);

            return true;
        }

        double calculateCounterRate(std::uint64_t previous, std::uint64_t current, double elapsedSeconds) noexcept {

            if (current < previous) {
                return 0.0;
            }

            const std::uint64_t difference = current - previous;

            const double rate = static_cast<double>(difference) / elapsedSeconds;

            return std::isfinite(rate) ? rate : 0.0;
        }

    }

    LinuxTrafficSampler::LinuxTrafficSampler(std::string procNetDevPath)
        : procNetDevPath_(std::move(procNetDevPath)) {
    }

    std::optional<TrafficSnapshot> LinuxTrafficSampler::sample(std::string_view interfaceName, TrafficClock::time_point sampledAt) {

        if (interfaceName.empty()) {
            return std::nullopt;
        }

        std::ifstream file(procNetDevPath_);

        if (!file.is_open()) {
            return std::nullopt;
        }

        const std::string contents{
            std::istreambuf_iterator<char>{file},
            std::istreambuf_iterator<char>{}
        };

        if (file.bad()) {
            return std::nullopt;
        }

        const auto counters = parseCounters(contents, interfaceName);

        if (!counters.has_value()) {
            return std::nullopt;
        }

        TrafficSnapshot snapshot{};

        snapshot.interfaceName = std::string(interfaceName);
        snapshot.counters = *counters;
        snapshot.sampledAt = sampledAt;

        if (previousCounters_.has_value() && std::string_view{previousInterfaceName_} == interfaceName) {

            const auto elapsed = std::chrono::duration<double>(sampledAt - previousSampleAt_);

            if (std::isfinite(elapsed.count()) && elapsed.count() > 0.0) {

                snapshot.rate = calculateRate(*previousCounters_, *counters, elapsed);

                snapshot.rateAvailable = true;
            }
        }

        previousInterfaceName_ = std::string(interfaceName);

        previousCounters_ = *counters;

        previousSampleAt_ = sampledAt;

        return snapshot;
    }

    void LinuxTrafficSampler::reset() noexcept {

        previousInterfaceName_.clear();

        previousCounters_.reset();

        previousSampleAt_ = {};
    }

    std::optional<TrafficCounters> LinuxTrafficSampler::parseCounters(std::string_view contents, std::string_view interfaceName) {

        if (interfaceName.empty()) {
            return std::nullopt;
        }

        std::size_t lineStart = 0;

        while (lineStart < contents.size()) {

            const std::size_t lineEnd = contents.find('\n', lineStart);

            const std::size_t length =
                lineEnd == std::string_view::npos
                    ? contents.size() - lineStart
                    : lineEnd - lineStart;

            const std::string_view line = contents.substr(lineStart, length);

            lineStart = lineEnd == std::string_view::npos
                ? contents.size()
               : lineEnd + 1;

            const std::size_t separator = line.rfind(':');

            if (separator == std::string_view::npos) {
                continue;
            }

            const std::string_view currentInterface = trim(line.substr(0, separator));

            if (currentInterface != interfaceName) {
                continue;
            }

            std::string_view fields = line.substr(separator + 1);

            std::array<std::uint64_t, NET_DEV_FIELD_COUNT> values{};

            for (auto& value : values) {

                if (!readUnsigned(fields, value)) {
                    return std::nullopt;
                }
            }

            if (!trim(fields).empty()) {
                return std::nullopt;
            }

            TrafficCounters counters{};

            counters.rxBytes = values[0];
            counters.rxPackets = values[1];
            counters.rxErrors = values[2];
            counters.rxDropped = values[3];

            counters.txBytes = values[8];
            counters.txPackets = values[9];
            counters.txErrors = values[10];
            counters.txDropped = values[11];

            return counters;
        }

        return std::nullopt;
    }

    TrafficRate LinuxTrafficSampler::calculateRate(const TrafficCounters& previous, const TrafficCounters& current, std::chrono::duration<double> elapsed) noexcept {

        TrafficRate result{};

        const double seconds = elapsed.count();

        if (!std::isfinite(seconds) || seconds <= 0.0) {
            return result;
        }

        result.rxBytesPerSecond = calculateCounterRate(previous.rxBytes, current.rxBytes, seconds);

        result.txBytesPerSecond = calculateCounterRate(previous.txBytes, current.txBytes, seconds);

        result.rxPacketsPerSecond = calculateCounterRate(previous.rxPackets, current.rxPackets, seconds);

        result.txPacketsPerSecond = calculateCounterRate(previous.txPackets, current.txPackets, seconds);

        return result;
    }

}
