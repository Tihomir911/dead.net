
#pragma once

#include "deadnet/network/connection_info.hpp"
#include "deadnet/network/network_probe.hpp"

namespace deadnet::network {

class LinuxNetworkProbe final : public NetworkProbe {
public:
    NetworkMeasurement measure() override;

    [[nodiscard]] ConnectionInfo getConnectionInfo() const;
};

}
