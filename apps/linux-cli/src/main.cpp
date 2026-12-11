#include "deadnet/cli/collectors/linux_interface_collector.hpp"
#include "deadnet/cli/collectors/linux_traffic_sampler.hpp"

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
#include <termios.h>
#include <unistd.h>
#include <vector>

namespace {

    using namespace deadnet::cli::collectors;

    constexpr std::string_view red = "\033[38;2;190;55;75m";
    constexpr std::string_view white = "\033[97m";
    constexpr std::string_view gray = "\033[90m";
    constexpr std::string_view reset = "\033[0m";
    
    volatile std::sig_atomic_t running = 1;
    
    void handleSignal(int) {

        running = 0;

    }

    class Terminal final {

        public:

            Terminal() {

                if (!isatty(STDIN_FILENO)) {
                    return;
                }
            }
    }
    
}