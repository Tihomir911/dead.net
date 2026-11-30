#include "deadnet/network/linux_network_monitor.hpp"

#include "deadnet/network/network_quality.hpp"

namespace deadnet::network {

    NetworkSnapshot LinuxNetworkMonitor::getSnapshot() {

        NetworkSnapshot snapshot{};

        const ConnectionInfo connection = probe_.getConnectionInfo();    
        
        if (connection.networkName.empty() || connection.ipAddress.empty()) {
            snapshot.status = ConnectionStatus::Disconnected;
            return snapshot;

        }

        snapshot.interface.name = connection.networkName;
        snapshot.interface.identifier = connection.ipAddress;

        snapshot.status = ConnectionStatus::Connected;

        snapshot.measurement = probe_.measure();

        snapshot.quality = evaluateNetworkQuality(snapshot.measurement);

        return snapshot;
    
    }
}