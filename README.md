# Orbit Janitor

A standalone, keyboard-first orbital salvage and maintenance game for Linux.

The canonical game design and decision record is in DESIGN.md.
Implementation boundaries and build instructions are in docs/ARCHITECTURE.md.

## Technology

- Qt 6.8+ / Qt Quick
- QML presentation
- C++20 simulation core
- CMake build system

The standalone application does not depend on Quickshell or Omarchy. Optional
desktop integration can be added later without coupling it to the game core.

## Current foundation

This branch establishes the application shell and code boundaries:

- A C++ application entry point loading an embedded QML module.
- A dark semantic-token theme baseline, ready for future palette integration.
- A reusable orbital viewport shell and telemetry panel.
- A Qt-facing simulation controller that exposes read-only clock telemetry to QML.
- A Qt-independent C++ core library.
- Foundational 2D vector math.
- A fixed-step simulation clock with bounded catch-up and safe configuration defaults.
- Headless core tests registered with CTest.
- GitHub Actions CI that configures, builds, smoke-tests application startup, and runs core tests.

The clock is configured but is not advanced until an application update loop drives
it. No orbital physics or gameplay rules have been implemented. The existing
Quickshell prototype files remain in the repository as historical reference and
are not part of the standalone executable.

## Build

Install Qt 6.8 or newer, CMake, and a C++20 compiler. Ensure the Qt Quick
Controls and Layouts QML modules are available at runtime.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/orbit-janitor

See docs/ARCHITECTURE.md for the design boundaries and performance rules.
