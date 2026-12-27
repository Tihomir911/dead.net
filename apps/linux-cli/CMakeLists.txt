add_library(deadnet_linux_cli_collectors STATIC src/collectors/linux_traffic_sampler.cpp src/collectors/linux_interface_collector.cpp src/collectors/linux_route_collector.cpp src/collectors/linux_network_info_collector.cpp)

target_include_directories(deadnet_linux_cli_collectors PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

deadnet_configure_project(deadnet_linux_cli_collectors)
deadnet_enable_warnings(deadnet_linux_cli_collectors)

add_executable(deadnet src/main.cpp src/ui/terminal.cpp)

target_link_libraries(deadnet PRIVATE deadnet_linux_cli_collectors)

deadnet_configure_project(deadnet)
deadnet_enable_warnings(deadnet)

if(BUILD_TESTING)

    add_executable(deadnet_linux_traffic_sampler_test tests/linux_traffic_sampler_test.cpp)

    target_link_libraries(deadnet_linux_traffic_sampler_test PRIVATE deadnet_linux_cli_collectors)

    deadnet_configure_project(deadnet_linux_traffic_sampler_test)
    deadnet_enable_warnings(deadnet_linux_traffic_sampler_test)

    add_test(NAME deadnet.linux_traffic_sampler COMMAND deadnet_linux_traffic_sampler_test)

    add_executable(deadnet_linux_interface_collector_test tests/linux_interface_collector_test.cpp)

    target_link_libraries(deadnet_linux_interface_collector_test PRIVATE deadnet_linux_cli_collectors)

    deadnet_configure_project(deadnet_linux_interface_collector_test)
    deadnet_enable_warnings(deadnet_linux_interface_collector_test)

    add_test(NAME deadnet.linux_interface_collector COMMAND deadnet_linux_interface_collector_test)

    add_executable(deadnet_linux_network_info_collector_test tests/linux_network_info_collector_test.cpp)

    target_link_libraries(deadnet_linux_network_info_collector_test PRIVATE deadnet_linux_cli_collectors)

    deadnet_configure_project(deadnet_linux_network_info_collector_test)
    deadnet_enable_warnings(deadnet_linux_network_info_collector_test)

    add_test(NAME deadnet.linux_network_info_collector COMMAND deadnet_linux_network_info_collector_test)

    add_executable(deadnet_linux_route_collector_test tests/linux_route_collector_test.cpp)

    target_link_libraries(deadnet_linux_route_collector_test PRIVATE deadnet_linux_cli_collectors)

    deadnet_configure_project(deadnet_linux_route_collector_test)
    deadnet_enable_warnings(deadnet_linux_route_collector_test)

    add_test(NAME deadnet.linux_route_collector COMMAND deadnet_linux_route_collector_test)
endif()
