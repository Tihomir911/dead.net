add_library(deadnet_core STATIC src/common/version.cpp src/network/network_quality.cpp src/network/speed_test.cpp src/geography/geographic_coordinate.cpp src/geography/geographic_bounds.cpp src/geography/geographic_distance.cpp src/geography/geographic_route.cpp src/measurement/measurement_point.cpp src/measurement/measurement_point_factory.cpp)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(deadnet_core PRIVATE src/network/linux_network_probe.cpp src/network/linux_network_monitor.cpp)
endif()

find_package(CURL REQUIRED)

target_link_libraries(deadnet_core PRIVATE CURL::libcurl)

target_include_directories(deadnet_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)

deadnet_configure_project(deadnet_core)
deadnet_enable_warnings(deadnet_core)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")

    add_executable(deadnet_speed_test_cli tools/speed_test_cli.cpp)

    target_link_libraries(deadnet_speed_test_cli PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_speed_test_cli)
    deadnet_enable_warnings(deadnet_speed_test_cli)

endif()

if(BUILD_TESTING)

    add_executable(deadnet_version_test tests/common/version_test.cpp)

    target_link_libraries(deadnet_version_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_version_test)
    deadnet_enable_warnings(deadnet_version_test)

    add_test(NAME deadnet.version COMMAND deadnet_version_test)

    add_executable(deadnet_network_quality_test tests/network/network_quality_test.cpp)

    target_link_libraries(deadnet_network_quality_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_network_quality_test)
    deadnet_enable_warnings(deadnet_network_quality_test)
    
    add_test(NAME deadnet.network_quality COMMAND deadnet_network_quality_test)

    add_executable(deadnet_speed_test_test tests/network/speed_test_test.cpp)

    target_link_libraries(deadnet_speed_test_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_speed_test_test)
    deadnet_enable_warnings(deadnet_speed_test_test)

    add_test(NAME deadnet.speed_test COMMAND deadnet_speed_test_test)

    add_executable(deadnet_geographic_distance_test tests/geography/geographic_distance_test.cpp)

    target_link_libraries(deadnet_geographic_distance_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_geographic_distance_test)
    deadnet_enable_warnings(deadnet_geographic_distance_test)

    add_test(NAME deadnet.geographic_distance COMMAND deadnet_geographic_distance_test)

    add_executable(deadnet_geographic_route_test tests/geography/geographic_route_test.cpp)

    target_link_libraries(deadnet_geographic_route_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_geographic_route_test)
    deadnet_enable_warnings(deadnet_geographic_route_test)

    add_test(NAME deadnet.geographic_route COMMAND deadnet_geographic_route_test)
    
    add_executable(deadnet_measurement_point_test  tests/measurement/measurement_point_test.cpp)

    target_link_libraries(deadnet_measurement_point_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_measurement_point_test)
    deadnet_enable_warnings(deadnet_measurement_point_test)

    add_test(NAME deadnet.measurement_point COMMAND deadnet_measurement_point_test)

    add_executable(deadnet_measurement_point_factory_test tests/measurement/measurement_point_factory_test.cpp )

    target_link_libraries(deadnet_measurement_point_factory_test PRIVATE deadnet_core)

    deadnet_configure_project(deadnet_measurement_point_factory_test)
    deadnet_enable_warnings(deadnet_measurement_point_factory_test)

    add_test(NAME deadnet.measurement_point_factory COMMAND deadnet_measurement_point_factory_test)

endif()