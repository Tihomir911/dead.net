#include "deadnet/cli/collectors/linux_interface_collector.hpp"
#include "deadnet/cli/collectors/linux_route_collector.hpp"
#include "deadnet/cli/collectors/linux_traffic_sampler.hpp"
#include "deadnet/cli/ui/terminal.hpp"

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <deque>
#include <iomanip>
#include <iostream>
#include <poll.h>
#include <sstream>
#include <string>
#include <string_view>
#include <optional>
#include <unistd.h>
#include <vector>

namespace {

    using namespace deadnet::cli::collectors;
    using deadnet::cli::ui::Terminal;

    constexpr std::string_view red = "\033[38;2;190;55;75m";
    constexpr std::string_view white = "\033[97m";
    constexpr std::string_view gray = "\033[90m";
    constexpr std::string_view reset = "\033[0m";

    volatile std::sig_atomic_t running = 1;

    void handleSignal(int) {
    
        running = 0;

    }

    /*class Terminal final {
        
        public:
    
            Terminal() {

                if (!isatty(STDIN_FILENO)) {
            
                    return;
        
                }

                if (tcgetattr(STDIN_FILENO, &original_) != 0) {
        
                    return;
        
                }

                termios raw = original_;
                raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
                raw.c_cc[VMIN] = 0;
                raw.c_cc[VTIME] = 0;

                if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        
                    return;
        
                }

                active_ = true;
                std::cout << "\033[?25l";
            }

            ~Terminal() {
            
                if (active_) {
            
                    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_);
            
                    std::cout << "\033[?25h" << reset << "\n" << std::flush;
        
                }
    
            }


            [[nodiscard]] bool active() const noexcept {

                return active_;

            }

        private:
    
            termios original_{};
            bool active_{false};
        };

        [[nodiscard]] std::string formatBytes(double bytes) {
    
            constexpr double unit = 1024.0;

            const char* suffixes[] = {"B", "KB", "MB", "GB", "TB"};

            std::size_t index = 0;

            while (bytes >= unit && index < 4) {
        
                bytes /= unit;
        
                ++index;
            }

            std::ostringstream output;
    
            output << std::fixed << std::setprecision(index == 0 ? 0 : 2)<< bytes << ' ' << suffixes[index];

            return output.str();
        }

        [[nodiscard]] std::string formatRate(double bytesPerSecond) {
    
            return formatBytes(bytesPerSecond) + "/s";

        }

        [[nodiscard]] std::string joinAddresses(const std::vector<std::string>& addresses) {
    
            if (addresses.empty()) {
    
                return "none";
    
            }

            std::string result;

            for (const auto& address : addresses) {
        
                if (!result.empty()) {
        
                    result += ", ";
        
                }

                result += address;
        }

        return result;
    
    }*/

    [[nodiscard]] std::string formatBytes(double bytes) {

        constexpr double unit = 1024.0;
        const char* suffixes[] = {"B", "KB", "MB", "GB", "TB"};

        std::size_t index = 0;

        while (bytes >= unit && index < 4) {
        
            bytes /= unit;
            ++index;
    
        }

        std::ostringstream output;

        output << std::fixed << std::setprecision(index == 0 ? 0 : 2) << bytes << ' ' << suffixes[index];

        return output.str();
    }

    [[nodiscard]] std::string formatRate(double bytesPerSecond) {
        return formatBytes(bytesPerSecond) + "/s";
    }

    [[nodiscard]] std::string joinAddresses(const std::vector<std::string>& addresses) {
    
        if (addresses.empty()) {    
    
            return "none";
    
        }

        std::string result;


        for (const auto& address : addresses) {

            if (!result.empty()) {

                result += ", ";

            }


            result += address;

        }

        return result;
    }

    [[nodiscard]] std::string makeBar(double value, double maximum) {
    
        constexpr std::size_t width = 24;

        std::size_t filled = 0;

        if (maximum > 0.0) {
    
            const double ratio = std::clamp(value / maximum, 0.0, 1.0);
    
            filled = static_cast<std::size_t>(ratio * width);
    
        }


        return std::string(filled, '#') + std::string(width - filled, ' ');
    }


    void drawGraph(const std::deque<TrafficRate>& history) {

        if (history.empty()) {

            return;

        }

        double maximum = 0.0;


        for (const auto& sample : history) {
    
            maximum = std::max(maximum, sample.rxBytesPerSecond);
    
            maximum = std::max(maximum, sample.txBytesPerSecond);
    
        }

        std::cout << red << "\nTRAFFIC HISTORY\n" << reset;


        for (const auto& sample : history) {

            std::cout << " RX [" << red << makeBar(sample.rxBytesPerSecond, maximum) << reset << "] " << formatRate(sample.rxBytesPerSecond) << '\n';

            std::cout << " TX [" << white << makeBar(sample.txBytesPerSecond, maximum) << reset << "] " << formatRate(sample.txBytesPerSecond) << '\n';
        }
    }

    void render(const std::vector<NetworkInterfaceInfo>& interfaces, std::size_t selected, const std::optional<TrafficSnapshot>& traffic, const std::deque<TrafficRate>& history)  {
        std::cout << "\033[2J\033[H";

        std::cout << "\n"
          << red << "  ┌──────────────────────────────────────────────────────────────┐\n"
          << "  │" << reset << "                                                              "
          << red << "│\n"
          << "  │  " << white << "██████╗ ███████╗ █████╗ ██████╗" 
          << red << "  .NET" << reset
          << "                                  "
          << red << "│\n"
          << "  │  " << gray << "NETWORK MONITOR" << reset
          << "                                           "
          << red << "│\n"
          << red << "  └──────────────────────────────────────────────────────────────┘\n"
          << reset;

        if (interfaces.empty()) {
            std::cout << "\nNo network interfaces found.\n";
            return;
        }

        const auto& interface = interfaces[selected];

        std::cout << white << "\nNETWORK INTERFACE\n" << reset;

        std::cout << " Name:       " << red << interface.name << reset << '\n';
        std::cout << " Type:       " << LinuxInterfaceCollector::toString(interface.kind) << '\n';
        std::cout << " State:      " << interface.state << '\n';
        std::cout << " MAC:        " << interface.macAddress << '\n';
        std::cout << " MTU:        " << interface.mtu << '\n';

        if (interface.speedMbps.has_value()) {
    
            std::cout << " Link speed: " << *interface.speedMbps << " Mbps\n";
    
        } else {
    
            std::cout << " Link speed: unknown\n";
    
        }

        std::cout << " IPv4:       " << joinAddresses(interface.ipv4Addresses) << '\n';
        std::cout << " IPv6:       " << joinAddresses(interface.ipv6Addresses) << '\n';

        std::cout << "\n" << white << "INTERFACE STATUS\n" << reset;
        std::cout << " UP:         " << (interface.isUp ? "yes" : "no") << '\n';
        std::cout << " RUNNING:    " << (interface.isRunning ? "yes" : "no") << '\n';

        std::cout << "\n" << white << "TRAFFIC\n" << reset;

        if (traffic.has_value()) {
    
            const auto& counters = traffic->counters;
    
            const auto& rate = traffic->rate;


            std::cout << " Download:   " << red << formatRate(rate.rxBytesPerSecond) << reset << '\n';

            std::cout << " Upload:     " << white << formatRate(rate.txBytesPerSecond) << reset << '\n';

            std::cout << " RX total:   " << formatBytes(static_cast<double>(counters.rxBytes)) << '\n';
            std::cout << " TX total:   " << formatBytes(static_cast<double>(counters.txBytes)) << '\n';

            std::cout << " RX packets: " << counters.rxPackets << '\n';
            std::cout << " TX packets: " << counters.txPackets << '\n';

            std::cout << " RX errors:  " << counters.rxErrors << '\n';
            std::cout << " TX errors:  " << counters.txErrors << '\n';

            std::cout << " RX dropped: " << counters.rxDropped << '\n';
            std::cout << " TX dropped: " << counters.txDropped << '\n';

            if (!traffic->rateAvailable) {
    
                std::cout << gray << "\n Waiting for the next sample to calculate speed..." << reset << '\n';
            
            }
    
        } else {
    
            std::cout << red << " Unable to read traffic counters.\n" << reset;
    
        }

        drawGraph(history);

        std::cout << red
                  << "\n============================================================\n"
                  << reset;

        std::cout << " Interface " << (selected + 1)
                  << "/" << interfaces.size() << '\n';

        std::cout << gray
                  << " [q] Quit  [n] Next interface  [p] Previous interface  [r] Reset graph\n"
                  << reset;

        std::cout << std::flush;
    }

}

int main() {

    std::signal(SIGINT, handleSignal);

    Terminal terminal;

    if (!terminal.active()) {
        std::cerr << "deadnet requires an interactive terminal.\n";
        return 1;
    }

    LinuxInterfaceCollector interfaceCollector;
    LinuxTrafficSampler trafficSampler;
    LinuxRouteCollector routeCollector;

    std::deque<TrafficRate> history;

    constexpr std::size_t maxHistory = 12;

    std::size_t selectedInterface = 0;

    while (running != 0) {
        const auto collected = interfaceCollector.collect();

        if (!collected.has_value()) {
            
            std::cout << "\033[2J\033[H" << red << "Unable to collect network interfaces.\n" << reset << std::flush;
        
        } else {
        
            const auto& interfaces = *collected;

            if (interfaces.empty()) {

                render(interfaces, 0, std::nullopt, history);

            } else {

                if (selectedInterface >= interfaces.size()) {

                    selectedInterface = 0;

                    trafficSampler.reset();

                    history.clear();
                }

                const auto& selected = interfaces[selectedInterface];

                const auto traffic = trafficSampler.sample(selected.name);

                if (traffic.has_value()) {

                    history.push_back(traffic->rate);

                    if (history.size() > maxHistory) {

                        history.pop_front();
                    }
                }

                render(interfaces, selectedInterface, traffic, history);
            }
        }

        pollfd input{};
        input.fd = STDIN_FILENO;
        input.events = POLLIN;

        const int result = poll(&input, 1, 1000);

        if (result <= 0 || (input.revents & POLLIN) == 0) {

            continue;

        }

        char key = '\0';

        if (read(STDIN_FILENO, &key, 1) != 1) {

            continue;

        }

        switch (key) {

            case 'q':

            case 'Q':

                running = 0;

                break;

            
            case 'n':
            
            case 'N':
            
                trafficSampler.reset();
                history.clear();
                ++selectedInterface;
                break;

            case 'p':

            case 'P':

                trafficSampler.reset();
                history.clear();

                if (selectedInterface > 0) {

                    --selectedInterface;

                }

                break;

            case 'r':
            case 'R':
                trafficSampler.reset();
                history.clear();
                break;

            default:
                break;
        }
    }

    return 0;
}
