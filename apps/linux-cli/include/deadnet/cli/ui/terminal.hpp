#pragma once

#include <termios.h>

namespace deadnet::cli::ui {

    class Terminal final {

        public:

            Terminal() noexcept;
            ~Terminal();

            Terminal(const Terminal&) = delete;
            Terminal& operator=(const Terminal&) = delete;

            Terminal(Terminal&&) = delete;
            Terminal& operator=(Terminal&&) = delete;

            [[nodiscard]] bool active() const noexcept;

        private:

            termios original_{};
            bool active_{false};

    };

} 
