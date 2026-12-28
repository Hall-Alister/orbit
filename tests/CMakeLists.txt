add_executable(orbit_core_tests test_core.cpp)
target_link_libraries(orbit_core_tests PRIVATE orbit_core)
add_test(NAME orbit_core_tests COMMAND orbit_core_tests)

add_executable(orbit_orbital_tests test_orbital_simulation.cpp)
target_link_libraries(orbit_orbital_tests PRIVATE orbit_core)
add_test(NAME orbit_orbital_tests COMMAND orbit_orbital_tests)

add_executable(orbit_orbital_runtime_tests test_orbital_runtime.cpp)
target_link_libraries(orbit_orbital_runtime_tests PRIVATE orbit_core)
add_test(NAME orbit_orbital_runtime_tests COMMAND orbit_orbital_runtime_tests)

add_executable(orbit_orbital_elements_tests test_orbital_elements.cpp)
target_link_libraries(orbit_orbital_elements_tests PRIVATE orbit_core)
add_test(NAME orbit_orbital_elements_tests COMMAND orbit_orbital_elements_tests)

add_executable(orbit_lateral_steering_tests test_lateral_steering.cpp)
target_link_libraries(orbit_lateral_steering_tests PRIVATE orbit_core)
add_test(NAME orbit_lateral_steering_tests COMMAND orbit_lateral_steering_tests)

add_executable(orbit_transfer_pacing_tests test_transfer_pacing.cpp)
target_link_libraries(orbit_transfer_pacing_tests PRIVATE orbit_core)
add_test(NAME orbit_transfer_pacing_tests COMMAND orbit_transfer_pacing_tests)

find_package(Qt6 6.8 REQUIRED COMPONENTS Qml Test)
add_executable(orbit_app_tests
    test_simulation_controller.cpp
    ../src/app/SimulationController.cpp
    ../src/app/SimulationController.h
)
target_include_directories(orbit_app_tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(orbit_app_tests PRIVATE orbit_core Qt6::Qml Qt6::Test)
add_test(NAME orbit_app_tests COMMAND orbit_app_tests)

add_executable(orbit_component_tests test_component.cpp)
target_link_libraries(orbit_component_tests PRIVATE orbit_core)
add_test(NAME orbit_component_tests COMMAND orbit_component_tests)
