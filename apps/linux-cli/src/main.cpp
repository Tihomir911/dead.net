#include "deadnet/cli/collectors/linux_interface_collector.hpp"
#include "deadnet/cli/collectors/linux_route_collector.hpp"
#include "deadnet/cli/collectors/linux_traffic_sampler.hpp"
#include "deadnet/cli/ui/terminal.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <poll.h>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/ioctl.h>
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

    [[nodiscard]] std::size_t visibleWidth(std::string_view value) {
    
        std::size_t width = 0;


        for (const unsigned char ch : value) {

            if ((ch & 0xC0U) != 0x80U) {

                ++width;

            }

        }


        return width;
    
    }


    [[nodiscard]] std::string fit(std::string_view value, std::size_t width) {

        std::string result;

        std::size_t used = 0;


        for (std::size_t i = 0; i < value.size();) {

            const auto ch = static_cast<unsigned char>(value[i]);


            std::size_t length = 1;

            if ((ch & 0xF8U) == 0xF0U) {

                length = 4;

            } else if ((ch & 0xF0U) == 0xE0U) {

                length = 3;

            } else if ((ch & 0xE0U) == 0xC0U) {

                length = 2;

            }


            if (used >= width) {

                break;

            }


            result.append(value.substr(i, length));

            i += length;

            ++used;

        }

        if (used < width) {

            result.append(width - used, ' ');

        }

        return result;
    }


    [[nodiscard]] std::string formatBytes(double bytes) {

        constexpr double unit = 1024.0;

        constexpr std::array<std::string_view, 5> suffixes{

            "B", "KB", "MB", "GB", "TB"

        };


        std::size_t index = 0;


        while (bytes >= unit && index < suffixes.size() - 1) {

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


    [[nodiscard]] std::string getHostname() {

        std::array<char, 256> hostname{};


        if (gethostname(hostname.data(), hostname.size() - 1) != 0) {

            return "unknown";

        }

        return hostname.data();

    }


    [[nodiscard]] std::string getUptime() {

        std::ifstream file("/proc/uptime");


        double seconds = 0.0;

        if (!(file >> seconds)) {

            return "unknown";

        }


        const auto total = static_cast<std::uint64_t>(seconds);


        const auto hours = total / 3600;

        const auto minutes = (total % 3600) / 60;

        const auto remainingSeconds = total % 60;


        std::ostringstream output;

        output << std::setfill('0') << std::setw(2) << hours << ':' << std::setw(2) << minutes << ':' << std::setw(2) << remainingSeconds;

        return output.str();

    }


    [[nodiscard]] std::size_t getTerminalWidth() {

        winsize size{};

        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) {

            return size.ws_col;

        }

        return 120;

    }


    [[nodiscard]] std::string firstAddress(const NetworkInterfaceInfo& interface) {

        if (!interface.ipv4Addresses.empty()) {

            return interface.ipv4Addresses.front();

        }

        if (!interface.ipv6Addresses.empty()) {

            return interface.ipv6Addresses.front();

        }

        return "No address";

    }


    [[nodiscard]] std::string interfaceSpeed(const NetworkInterfaceInfo& interface) {

        if (!interface.speedMbps.has_value()) {

            return "speed unknown";

        }

        return std::to_string(*interface.speedMbps) + " Mbps";

    }


    [[nodiscard]] std::string makeSparkline(const std::deque<TrafficRate>& history, bool download) {
    
        constexpr std::array<std::string_view, 8> bars{
    
            "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"
    
        };


        if (history.empty()) {

            return "Waiting for samples...";

        }


        double maximum = 0.0;


        for (const auto& sample : history) {

            maximum = std::max(maximum, sample.rxBytesPerSecond);

            maximum = std::max(maximum, sample.txBytesPerSecond);

        }


        std::string result;


        for (const auto& sample : history) {

            const double value = download ? sample.rxBytesPerSecond : sample.txBytesPerSecond;

            std::size_t index = 0;

            if (maximum > 0.0) {

                const double ratio = std::clamp(value / maximum, 0.0, 1.0);

                index = static_cast<std::size_t>(ratio * 7.0);

            }

            result += bars[index];

        }

        return result;
    }


    [[nodiscard]] std::string makePanelTop(std::string_view title, std::size_t width) {
    
        std::string result = "┌─ ";
    
        result += title;
    
        result += ' ';

        const std::size_t used = visibleWidth(result) + 1;

        if (width > used) {

            for (std::size_t i = used; i < width; ++i) {

                result += "─";

            }

        }

        result += "┐";

        return result;
    }

    [[nodiscard]] std::string makePanelBottom(std::size_t width) {
    
        std::string result = "└";

        if (width > 2) {

            for (std::size_t i = 0; i < width - 2; ++i) {

                result += "─";

            }

        }

        result += "┘";

        return result;

    }

    void drawPanelPair(std::string_view leftTitle, const std::vector<std::string>& leftRows, std::size_t leftWidth, std::string_view rightTitle, const std::vector<std::string>& rightRows, std::size_t rightWidth, const std::vector<bool>& leftAccent = {}) {
        
        std::cout << red << makePanelTop(leftTitle, leftWidth) << "  " << makePanelTop(rightTitle, rightWidth) << reset << '\n';

        const std::size_t rowCount = std::max(leftRows.size(), rightRows.size());

        for (std::size_t i = 0; i < rowCount; ++i) {
    
            const std::string left = i < leftRows.size() ? leftRows[i] : "";
    
            const std::string right = i < rightRows.size() ? rightRows[i] : "";


            const bool accent = i < leftAccent.size() && leftAccent[i];

            std::cout << red << "│ " << reset << (accent ? red : white) << fit(left, leftWidth - 4) << reset << red << " │  │ " << reset << white << fit(right, rightWidth - 4) << reset << red << " │" << reset << '\n';

        }

        std::cout << red << makePanelBottom(leftWidth) << "  " << makePanelBottom(rightWidth) << reset << '\n';
    }   

    void drawPanel( std::string_view title, const std::vector<std::string>& rows, std::size_t width) {
   
        std::cout << red << makePanelTop(title, width) << reset << '\n';


        for (const auto& row : rows) {

            std::cout << red << "│ " << reset << white << fit(row, width - 4) << reset << red << " │" << reset << '\n';

        }

        std::cout << red << makePanelBottom(width) << reset << '\n';
    }

    void renderHeader(std::size_t width, std::string_view status) {
    
        constexpr std::size_t logoWidth = 37;
        constexpr std::size_t suffixWidth = 24;
    
        const std::size_t rightWidth = width > logoWidth + suffixWidth + 6
            ? width - logoWidth - suffixWidth - 6
            : 8;

        const std::array<std::string_view, 6> logo{
            " ██████╗ ███████╗ █████╗ ██████╗",
            " ██╔══██╗██╔════╝██╔══██╗██╔══██╗",
            " ██║  ██║█████╗  ███████║██║  ██║",
            " ██║  ██║██╔══╝  ██╔══██║██║  ██║",
            " ██████╔╝███████╗██║  ██║██████╔╝",
            " ╚═════╝ ╚══════╝╚═╝  ╚═╝╚═════╝"
        };

        const std::array<std::string_view, 6> suffix{
            " .██╗ ███╗   ██╗███████╗",
            "███║ ████╗  ██║██╔════╝",
            "╚██║ ██╔██╗ ██║█████╗",
            " ██║ ██║╚██╗██║██╔══╝",
            " ██║ ██║ ╚████║███████╗",
            " ╚═╝ ╚═╝  ╚═══╝╚══════╝"
        };

        const std::array<std::string, 6> info{
    
            "NETWORK MONITOR",
    
            "SYSTEM STATUS: " + std::string(status),
    
            "────────────────────────────────",
    
            "HOST: " + getHostname(),
    
            "UPTIME: " + getUptime(),
    
            ""
        };

        for (std::size_t i = 0; i < logo.size(); ++i) {
    
            std::cout << white << fit(logo[i], logoWidth)
                      << red << fit(suffix[i], suffixWidth) << reset
                      << "  ";

            if (i == 1) {
                std::cout << (status == "OPERATIONAL" ? white : red);
            } else if (i == 0) {
                std::cout << red;
            } else {
                std::cout << gray;
            }

            std::cout << fit(info[i], rightWidth) << reset << '\n';
        }


        std::cout << '\n';
    }


    [[nodiscard]] std::vector<std::string> makeInterfaceRows( const std::vector<NetworkInterfaceInfo>& interfaces, std::size_t selected, std::vector<bool>& accents) {

        std::vector<std::string> rows;


        for (std::size_t i = 0; i < interfaces.size(); ++i) {

            const auto& interface = interfaces[i];

            const bool active = i == selected;

            const std::string marker = active ? "● " : "○ ";

            const std::string state = interface.isUp ? "UP" : "DOWN";


            std::ostringstream line;

            line << marker << std::left << std::setw(15) << interface.name << std::setw(12) << LinuxInterfaceCollector::toString(interface.kind) << state;


            rows.push_back(line.str());

            accents.push_back(active);


            rows.push_back("  " + firstAddress(interface) + "    " + interfaceSpeed(interface));

            accents.push_back(false);
        }


        if (rows.empty()) {

            rows.emplace_back("No network interfaces found.");

            accents.push_back(false);

        }

        return rows;
    }


    [[nodiscard]] std::vector<std::string> makeTrafficRows(const std::optional<TrafficSnapshot>& traffic, const std::deque<TrafficRate>& history) {

        std::vector<std::string> rows;


        if (!traffic.has_value()) {

            rows.emplace_back("Traffic counters unavailable.");

            return rows;

        }


        rows.push_back("DOWNLOAD       " + formatRate(traffic->rate.rxBytesPerSecond));
        rows.push_back("UPLOAD         " + formatRate(traffic->rate.txBytesPerSecond));
        rows.emplace_back("");
        rows.emplace_back("LIVE GRAPH");
        rows.push_back("RX  " + makeSparkline(history, true));
        rows.push_back("TX  " + makeSparkline(history, false));


        if (!traffic->rateAvailable) {

            rows.emplace_back("Waiting for the next sample...");

        }


        return rows;
    }


    [[nodiscard]] std::vector<std::string> makeRouteRows(const std::optional<std::vector<NetworkRoute>>& routes) {

        std::vector<std::string> rows;


        std::ostringstream header;

        header << std::left << std::setw(23) << "DESTINATION" << std::setw(23) << "GATEWAY" << std::setw(15) << "INTERFACE" << std::setw(8) << "METRIC";

        rows.push_back(header.str());


        if (!routes.has_value()) {

            rows.emplace_back("Unable to read routing table.");

            return rows;

        }


        auto sorted = *routes;


        std::stable_sort(sorted.begin(), sorted.end(),

            [](const NetworkRoute& a, const NetworkRoute& b) {
    
                if (a.isDefault != b.isDefault) {
    
                    return a.isDefault;
    
                }


                return a.metric < b.metric;

            });


            if (sorted.empty()) {

                rows.emplace_back("No routes available.");

                return rows;

            }

            constexpr std::size_t maxDisplayedRoutes = 8;


            for (std::size_t i = 0; i < std::min(sorted.size(), maxDisplayedRoutes); ++i) {

                const auto& route = sorted[i];


                const std::string destination = route.isDefault ? (route.family == RouteAddressFamily::IPv4 ? "0.0.0.0/0" : "::/0") : route.destination + "/" + std::to_string(route.prefixLength);


                const std::string gateway = route.isGateway ? route.gateway : "-";


                std::ostringstream line;

                line << std::left << std::setw(23) << destination << std::setw(23) << gateway << std::setw(15) << route.interfaceName << std::setw(8) << route.metric;

            rows.push_back(line.str());
        }

        if (sorted.size() > maxDisplayedRoutes) {
    
            rows.emplace_back("...");
    
        }

        return rows;
    }

    void render(const std::vector<NetworkInterfaceInfo>& interfaces, std::size_t selected, const std::optional<TrafficSnapshot>& traffic, const std::deque<TrafficRate>& history, const std::optional<std::vector<NetworkRoute>>& routes, bool collectionAvailable) {

        std::cout << "\033[2J\033[H";


        const std::size_t terminalWidth = getTerminalWidth();

        const std::size_t availableWidth = terminalWidth > 2 ? terminalWidth - 2 : 60;


        const std::size_t width = std::max<std::size_t>(60, std::min<std::size_t>(availableWidth, 120));


        const std::string_view status = !collectionAvailable ? "DEGRADED" : (interfaces.empty() ? "NO INTERFACES" : "OPERATIONAL");

        renderHeader(width, status);


        std::vector<bool> accents;

        const auto interfaceRows = makeInterfaceRows(interfaces, selected, accents);

        const auto trafficRows = makeTrafficRows(traffic, history);


        if (width >= 96) {

            const std::size_t leftWidth = (width - 2) / 2;

            const std::size_t rightWidth = width - leftWidth - 2;


            drawPanelPair("NETWORK INTERFACES", interfaceRows, leftWidth, "LIVE TRAFFIC", trafficRows, rightWidth, accents);
    
        } else {
    
            drawPanel("NETWORK INTERFACES", interfaceRows, width);
    
            drawPanel("LIVE TRAFFIC", trafficRows, width);
    
        }

        std::cout << '\n';

        drawPanel("ROUTING TABLE", makeRouteRows(routes), width);


        std::cout << '\n'
                  << gray
                  << "[Q] QUIT   [N/P] INTERFACE   [R] RESET GRAPH"
                  << reset
                  << '\n'
              <<     std::flush;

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

    constexpr std::size_t maxHistory = 24;

    std::size_t selectedInterface = 0;
    std::size_t interfaceCount = 0;

    while (running != 0) {
    
        const auto collected = interfaceCollector.collect();

        std::vector<NetworkInterfaceInfo> interfaces;
        std::optional<TrafficSnapshot> traffic;

        if (collected.has_value()) {

            interfaces = *collected;
            interfaceCount = interfaces.size();

            if (!interfaces.empty()) {

                if (selectedInterface >= interfaces.size()) {

                    selectedInterface = 0;
                    trafficSampler.reset();
                    history.clear();

                }

                traffic = trafficSampler.sample(interfaces[selectedInterface].name);

                if (traffic.has_value() && traffic->rateAvailable) {

                    history.push_back(traffic->rate);

                    if (history.size() > maxHistory) {

                        history.pop_front();

                    }

                }
            }
        } else {

            interfaceCount = 0;
            trafficSampler.reset();
            history.clear();

        }

        const auto routes = routeCollector.collect();

        render( interfaces, selectedInterface, traffic, history, routes, collected.has_value());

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
                if (interfaceCount > 0) {

                    selectedInterface = (selectedInterface + 1) % interfaceCount;
                    trafficSampler.reset();
                    history.clear();

                }
                break;

            case 'p':

            case 'P':

                if (interfaceCount > 0) {
    
                    selectedInterface = selectedInterface == 0
                        ? interfaceCount - 1
                        : selectedInterface - 1;

                    trafficSampler.reset();
                    history.clear();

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