
<h3 align="center">Know where the signal dies.</h3>

<p align="center">
  <img src="assets/banners/readme-banner.jpg" width="100%" alt="dead.net banner">
</p>

<p align="center">
  <i>Map the network. Find the dead zones.</i>
</p>

---

## 🌐 About

**dead.net** is a cross-platform network monitoring and mapping platform designed to visualize real-world internet connectivity.

It continuously collects network measurements, associates them with geographic coordinates, and transforms raw connection data into an interactive map of network quality.

The goal is simple: understand not only how fast your internet is, but also **where your connection works, where it struggles, and where the signal disappears.**

Unlike traditional speed-testing applications, dead.net focuses on the geographical and historical aspect of connectivity.

## Core Features

- 📶 **Network Monitoring** — Periodically measure network quality and connection status.
- 🚀 **Speed Testing** — Measure Download, Upload, Ping, Jitter and Packet Loss.
- 🗺️ **Interactive Maps** — Visualize connection quality through geographically distributed measurements.
- 📍 **Location Tracking** — Associate measurements with geographic coordinates.
- 🔴 **Dead Zone Detection** — Identify areas with repeatedly confirmed connectivity problems.
- 📅 **Daily Map History** — Keep detailed maps of the last seven days.
- 🗃️ **Historical Aggregation** — Combine older measurements into a unified local map.
- ⚙️ **Background Monitoring** — Collect measurements at configurable time intervals, subject to operating system restrictions.
- 💾 **Local-First Storage** — Keep measurements, settings and history directly on the device.

## Network Quality

Each measurement is represented by a color indicating the observed connection quality.

| Color | Connection Quality |
|:---:|---|
| 🟢 | Excellent |
| 🟡 | Average |
| 🟠 | Poor |
| 🔴 | Very Poor |
| ⬛ | No Connection |

Repeated measurements help distinguish persistent dead zones from temporary connection failures.

## Architecture

dead.net is designed around a shared computational core and two independent native mobile applications.

The interface, network measurements, geographic analysis and data storage are separated into independent components.

```mermaid
flowchart TB
    A["Android Application<br/>Kotlin + XML"]
    B["iOS Application<br/>Swift + SwiftUI"]

    A --> C["Shared API / Bridge"]
    B --> C

    C --> D["DEAD.NET CORE<br/>C++"]

    D --> E["Network Engine"]
    D --> F["Measurement Engine"]
    D --> G["Map Engine"]
    D --> H["Dead Zone Engine"]
    D --> I["History Engine"]
    D --> J["Storage Engine"]
    D --> K["Settings Engine"]

    J --> L[("SQLite Database")]

    M["Python Tools"] -.-> D
    M -.-> L
```

### Core Technologies

| Component | Technology | Responsibility |
|---|---|---|
| Shared Core | C++ | Main application logic and computation |
| Android | Kotlin + XML | Native Android interface and system integration |
| iOS | Swift + SwiftUI | Native iOS interface and system integration |
| Android Bridge | JNI | Kotlin-to-C++ communication |
| iOS Bridge | Objective-C++ | Swift-to-C++ communication |
| Local Database | SQLite | Measurements, history and settings |
| Development Tools | Python | Data analysis, experiments and testing |
| Build System | CMake | Cross-platform C++ core configuration |

### Native Maps

Each platform uses its native mapping solution:

- **Android:** Google Maps SDK.
- **iOS:** Apple MapKit.

The shared C++ core handles geographic data and map-related logic independently of the platform-specific rendering SDKs.

### Core Modules

- **Network Engine** — Network connectivity and performance measurements.
- **Measurement Engine** — Processing and validation of measurement results.
- **Map Engine** — Geographic points and spatial data.
- **Dead Zone Engine** — Detection and updating of areas with poor or unavailable connectivity.
- **History Engine** — Daily sessions, historical maps and aggregation.
- **Storage Engine** — Local SQLite database operations.
- **Settings Engine** — Monitoring configuration and application preferences.

## Local-First Design

The first version of dead.net is designed to operate entirely on the user's device.

There is no account system, registration, cloud synchronization or shared community database in the initial release.

All measurements and application data are stored locally using SQLite.

### History System

The application maintains:

- **7 daily maps** — Detailed measurements from the latest seven days.
- **1 aggregated map** — A unified representation of older measurements.

As measurements become older than the seven-day history window, they are spatially aggregated to avoid unnecessary duplication and excessive map density.

## Python & Future Expansion

Python is used as a supporting development environment rather than a runtime backend inside the mobile applications.

Its responsibilities include:

- Measurement data analysis.
- Algorithm experiments.
- Test data generation.
- Visualization and validation of results.

The architecture also leaves room for future server-side expansion.

Potential future technologies:

- FastAPI — Server-side backend.
- PostgreSQL + PostGIS — Centralized geographic data storage.
- Community coverage — Shared network quality maps.

**These features are not part of the initial local-only release.**

## Platforms

| Platform | Interface | Mapping |
|---|---|---|
| Android | Kotlin + XML | Google Maps |
| iOS | Swift + SwiftUI | Apple MapKit |

Both applications use the same C++ core while retaining their own native interfaces and platform-specific integrations.

## From Measurement to Map

The key idea behind dead.net is to turn individual network tests into a useful record of connectivity over time.

```mermaid
flowchart LR
    A["Network Test"] --> B["Location + Timestamp"]
    B --> C["Validation"]
    C --> D[("SQLite")]
    D --> E["Interactive Map"]
```

A measurement combines network performance data with its location, timestamp, connection type and test status. This makes it possible to compare results collected in the same area at different times.

The presence of a failed measurement does not necessarily indicate a permanent dead zone. Repeated observations provide more meaningful evidence, while unavailable metrics remain missing rather than being treated as zero.

## Data Model

The local database is organized around individual measurements and their relationship to daily sessions.

| Table | Purpose |
|---|---|
| `measurements` | Individual network test results and geographic coordinates |
| `daily_sessions` | Grouping measurements by date |
| `dead_zones` | Records linked to measurements associated with connectivity problems |
| `map_aggregates` | Historical geographic summaries and measurement counts |
| `settings` | Monitoring preferences and measurement intervals |
| `schema_migrations` | Database schema version tracking |

Keeping the measurement history separate from aggregated data allows the project to preserve recent detail while building a compact long-term view of connectivity.

## Development & Testing

The repository includes a Python-based development workflow for experimenting with geographic network data before integrating the same concepts into the mobile applications.

- [Test Data Generator](python/tools/generate_test_data.py) — Creates synthetic network measurements in a local SQLite database.
- [Map Visualization](python/tools/visualize_map.py) — Reads stored measurements and displays interactive, clustered markers using Folium.
- [Database Schema](core/database/schema.sql) — Defines the structure and constraints of the local database.

The Python map is a development prototype, not the final mobile interface. It provides a way to inspect individual measurements, validate the database structure and experiment with how network data is presented on a map.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

### Build and Run the Linux CLI

The Linux CLI is included by the top-level CMake configuration only when the target system is Linux. The repository provides Debug and Release presets.

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/apps/linux-cli/deadnet
```

To run the configured test suite:

```bash
ctest --preset debug
```

The exact executable location follows the CMake binary directory and generator configuration. A C++20-compatible compiler and CMake 3.21 or newer are required by the project configuration.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

### Build and Run the Linux CLI

The Linux CLI is included by the top-level CMake configuration only when the target system is Linux. The repository provides Debug and Release presets.

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/apps/linux-cli/deadnet
```

To run the configured test suite:

```bash
ctest --preset debug
```

The exact executable location follows the CMake binary directory and generator configuration. A C++20-compatible compiler and CMake 3.21 or newer are required by the project configuration.

## Smart Wi-Fi Assistant

The mobile product direction also includes a Smart Wi-Fi Assistant: a set of features intended to help users understand nearby Wi-Fi networks, evaluate connection conditions and make more informed network choices. This functionality belongs to the Android and iOS applications and their platform-specific system adapters; it is separate from the Linux terminal application described above.

The assistant is designed to provide context and recommendations while keeping the user in control of connection changes. Actual scanning and connection-management capabilities depend on the operating system, device permissions and platform APIs.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

### Build and Run the Linux CLI

The Linux CLI is included by the top-level CMake configuration only when the target system is Linux. The repository provides Debug and Release presets.

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/apps/linux-cli/deadnet
```

To run the configured test suite:

```bash
ctest --preset debug
```

The exact executable location follows the CMake binary directory and generator configuration. A C++20-compatible compiler and CMake 3.21 or newer are required by the project configuration.

## Smart Wi-Fi Assistant

The mobile product direction also includes a Smart Wi-Fi Assistant: a set of features intended to help users understand nearby Wi-Fi networks, evaluate connection conditions and make more informed network choices. This functionality belongs to the Android and iOS applications and their platform-specific system adapters; it is separate from the Linux terminal application described above.

The assistant is designed to provide context and recommendations while keeping the user in control of connection changes. Actual scanning and connection-management capabilities depend on the operating system, device permissions and platform APIs.

### Smart Wi-Fi — Planned Capabilities

| Capability | Purpose |
|---|---|
| Wi-Fi discovery | Present networks and connection information made available by the operating system |
| Connection quality assessment | Combine available signal and connection indicators into an understandable quality estimate |
| Network trust assessment | Help distinguish familiar or preferred networks from networks that require additional attention |
| Intelligent network choice | Recommend a suitable available network using quality and user preferences |
| Preferred networks | Let users define networks they recognize and prefer |
| Connection status | Explain the current connection and the information available about it |
| Battery-aware scanning | Adapt scan activity to platform limits and resource considerations |

The assistant should avoid presenting incomplete system information as certainty. Where an operating system restricts access to scan results or network details, the interface must communicate that limitation rather than imply that every nearby network can always be inspected.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

### Build and Run the Linux CLI

The Linux CLI is included by the top-level CMake configuration only when the target system is Linux. The repository provides Debug and Release presets.

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/apps/linux-cli/deadnet
```

To run the configured test suite:

```bash
ctest --preset debug
```

The exact executable location follows the CMake binary directory and generator configuration. A C++20-compatible compiler and CMake 3.21 or newer are required by the project configuration.

## Smart Wi-Fi Assistant

The mobile product direction also includes a Smart Wi-Fi Assistant: a set of features intended to help users understand nearby Wi-Fi networks, evaluate connection conditions and make more informed network choices. This functionality belongs to the Android and iOS applications and their platform-specific system adapters; it is separate from the Linux terminal application described above.

The assistant is designed to provide context and recommendations while keeping the user in control of connection changes. Actual scanning and connection-management capabilities depend on the operating system, device permissions and platform APIs.

### Smart Wi-Fi — Planned Capabilities

| Capability | Purpose |
|---|---|
| Wi-Fi discovery | Present networks and connection information made available by the operating system |
| Connection quality assessment | Combine available signal and connection indicators into an understandable quality estimate |
| Network trust assessment | Help distinguish familiar or preferred networks from networks that require additional attention |
| Intelligent network choice | Recommend a suitable available network using quality and user preferences |
| Preferred networks | Let users define networks they recognize and prefer |
| Connection status | Explain the current connection and the information available about it |
| Battery-aware scanning | Adapt scan activity to platform limits and resource considerations |

The assistant should avoid presenting incomplete system information as certainty. Where an operating system restricts access to scan results or network details, the interface must communicate that limitation rather than imply that every nearby network can always be inspected.

### Decision Flow and User Control

```mermaid
flowchart TD
    A["Wi-Fi information available from OS"] --> B["Collect permitted network details"]
    B --> C["Assess available quality indicators"]
    C --> D["Apply user preferences"]
    D --> E["Evaluate network trust context"]
    E --> F["Present status and recommendation"]
    F --> G{"User chooses to switch?"}
    G -->|Yes| H["Request OS-supported connection action"]
    G -->|No| I["Keep current connection"]
    H --> J["Show resulting connection status"]
    I --> J
```

Recommendations do not silently override the user's choice. Connection changes must use supported operating-system mechanisms and respect any required system confirmation.

## Linux CLI

The repository also contains a native Linux command-line application, built as a separate target named `deadnet`. It complements the mobile direction of the project: the mobile applications focus on geographic network-quality mapping, while the CLI provides a compact live view of the current Linux host and its network state.

The terminal interface is designed for interactive use and refreshes its information while running. It uses a restrained dark-terminal presentation with red accents, framed panels and a compact DEAD.NET header.

### Linux CLI — Current Capabilities

| Area | Information |
|---|---|
| Host status | Hostname, uptime and overall collection status |
| Network interfaces | Interface name, type, link state, available IP address and reported link speed |
| Live traffic | Current download and upload rates for the selected interface |
| Traffic history | A short rolling RX/TX sparkline built from recent samples |
| Routing table | IPv4/IPv6 routes, destination, gateway, interface and route metric |

The displayed values are collected from the running Linux system. If a value cannot be read or is not provided by the system, the CLI reports it as unavailable instead of inventing a value.

### Interface and Traffic Monitoring

The interface collector reads Linux network-interface information, including interface type, operational state, MAC address, IPv4/IPv6 addresses, MTU and link-speed data where the system exposes it. The current terminal view presents the most relevant interface summary and allows the user to switch the interface used for traffic sampling.

The traffic sampler calculates receive (RX) and transmit (TX) rates from interface counters. Recent samples are retained in a bounded in-memory history and rendered as compact live graphs. Switching the selected interface or resetting the graph clears the previous sample history so that rates from different interfaces are not mixed.

### Routing and Network Information

The routing collector reads the Linux IPv4 and IPv6 routing tables and prepares route entries containing destination prefixes, gateways, interface names, metrics and default-route information. The terminal view prioritizes default routes and limits the number of displayed rows to keep the layout readable.

A separate network-information collector is also present in the CLI module. It combines interface and gateway information with the system hostname and DNS server entries parsed from the resolver configuration. The collector distinguishes local resolver stub addresses from directly configured DNS server addresses.

### Linux CLI — Runtime Layout

The terminal layout is split into focused panels. The header shows host identity and uptime; the main area presents interface and traffic information; the routing panel provides a compact view of the active routes.

```mermaid
flowchart TB
    A["Linux host"]
    A --> B["Interface collector"]
    A --> C["Traffic sampler"]
    A --> D["Route collector"]
    A --> E["Network information collector"]
    B --> F["Terminal UI"]
    C --> F
    D --> F
    E --> F
    F --> G["Live interface and traffic panels"]
    F --> H["Routing table panel"]
```

The collectors are kept separate from terminal rendering so that system data acquisition and presentation can evolve independently.

### Controls

| Key | Action |
|:---:|---|
| `N` | Select the next network interface |
| `P` | Select the previous network interface |
| `R` | Reset the traffic graph and sampling history |
| `Q` | Exit the application |

The application expects an interactive terminal. It handles the interrupt signal and exits the terminal loop when the user requests to quit.

### Build and Run the Linux CLI

The Linux CLI is included by the top-level CMake configuration only when the target system is Linux. The repository provides Debug and Release presets.

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/apps/linux-cli/deadnet
```

To run the configured test suite:

```bash
ctest --preset debug
```

A C++20-compatible compiler and CMake 3.21 or newer are required by the project configuration.

## Smart Wi-Fi Assistant

The mobile product direction also includes a Smart Wi-Fi Assistant: a set of features intended to help users understand nearby Wi-Fi networks, evaluate connection conditions and make more informed network choices. This functionality belongs to the Android and iOS applications and their platform-specific system adapters; it is separate from the Linux terminal application described above.

The assistant is designed to provide context and recommendations while keeping the user in control of connection changes. Actual scanning and connection-management capabilities depend on the operating system, device permissions and platform APIs.

### Smart Wi-Fi — Planned Capabilities

| Capability | Purpose |
|---|---|
| Wi-Fi discovery | Present networks and connection information made available by the operating system |
| Connection quality assessment | Combine available signal and connection indicators into an understandable quality estimate |
| Network trust assessment | Help distinguish familiar or preferred networks from networks that require additional attention |
| Intelligent network choice | Recommend a suitable available network using quality and user preferences |
| Preferred networks | Let users define networks they recognize and prefer |
| Connection status | Explain the current connection and the information available about it |
| Battery-aware scanning | Adapt scan activity to platform limits and resource considerations |

The assistant should avoid presenting incomplete system information as certainty. Where an operating system restricts access to scan results or network details, the interface must communicate that limitation rather than imply that every nearby network can always be inspected.

### Decision Flow and User Control

```mermaid
flowchart TD
    A["Wi-Fi information available from OS"] --> B["Collect permitted network details"]
    B --> C["Assess available quality indicators"]
    C --> D["Apply user preferences"]
    D --> E["Evaluate network trust context"]
    E --> F["Present status and recommendation"]
    F --> G{"User chooses to switch?"}
    G -->|Yes| H["Request OS-supported connection action"]
    G -->|No| I["Keep current connection"]
    H --> J["Show resulting connection status"]
    I --> J
```

Recommendations do not silently override the user's choice. Connection changes must use supported operating-system mechanisms and respect any required system confirmation.

## Development Principles

- **Data integrity** — Keep measured values, missing data and failed tests distinguishable.
- **Modularity** — Separate measurement logic, storage and presentation.
- **Privacy by design** — Keep location and measurement history on the device in the initial release.
- **Resource awareness** — Balance monitoring frequency with battery use, mobile data consumption and platform restrictions.

dead.net is built around a simple idea: a single speed test tells you how your connection behaves at one moment. A map of repeated measurements can help explain how it behaves across places and over time.

## Project Status

**Currently in development.**

dead.net is an evolving engineering project. Its architecture and initial functionality are being developed incrementally.

The repository structure is designed to support long-term development, modularity and future expansion.


---

<p align="center">
  <strong>dead.net</strong>
  <br>
  <i>Know where the signal dies.</i>
  <br><br>
  <sub>Built to map the invisible.</sub>
</p>
