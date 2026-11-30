#pragma once

#include "deadnet/network/linux_network_probe.hpp"
#include "deadnet/network/network_monitor.hpp"

namespace deadnet::network {

class LinuxNetworkMonitor final : public NetworkMonitor {
public:
    NetworkSnapshot getSnapshot() override;

private:
    LinuxNetworkProbe probe_{};
};
}
