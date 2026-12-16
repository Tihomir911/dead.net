#include "deadnet/cli/ui/terminal.hpp"

#include <iostream>
#include <unistd.h>

namespace deadnet::cli::ui {

    Terminal::Terminal() noexcept {

        if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {

            return;

        }

        if (tcgetattr(STDIN_FILENO, &original_) == -1) {

            return;

        }

        termios raw = original_;

        raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;

        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {

            return;

        }

        active_ = true;

        std::cout << "\033[?1049h";
        std::cout << "\033[?25l";
        std::cout.flush();

    }

    Terminal::~Terminal() {

        if (!active_) {

            return;

        }

        tcsetattr(STDIN_FILENO,  TCSAFLUSH, &original_);

        std::cout << "\033[?25h";
        std::cout << "\033[0m";
        std::cout << "\033[?1049l";
        std::cout.flush();

    }

    bool Terminal::active() const noexcept {
        
        return active_;
    
    }
}