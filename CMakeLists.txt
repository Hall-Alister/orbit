cmake_minimum_required(VERSION 3.21)

project(orbit-janitor VERSION 0.2.0 DESCRIPTION "A keyboard-first orbital salvage and maintenance game" LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick)
qt_standard_project_setup(REQUIRES 6.8)

# The Qt-free core has a struct member named `slots`. Disable the Qt keyword
# macros for every target so Qt and core headers can be included in any order;
# Qt code uses Q_SIGNALS, Q_SLOTS, and Q_EMIT instead.
add_compile_definitions(QT_NO_KEYWORDS)

add_subdirectory(src/core)

qt_add_executable(orbit-janitor
    src/app/main.cpp
)

target_include_directories(orbit-janitor PRIVATE
    ${PROJECT_SOURCE_DIR}/src/app
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(orbit-janitor
    URI OrbitJanitor
    VERSION 1.0
    SOURCES
        src/app/SimulationController.h
        src/app/SimulationController.cpp
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/components/OrbitalViewport.qml
        qml/components/TelemetryPanel.qml
        qml/components/ComponentConditionSection.qml
        qml/components/FlightKeyboardHandler.qml
        qml/components/StationMenu.qml
)

target_link_libraries(orbit-janitor PRIVATE Qt6::Quick orbit_core)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
