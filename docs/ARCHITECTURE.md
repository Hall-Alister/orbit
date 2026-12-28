# Orbit Janitor: application architecture

**Status:** Initial implementation baseline  
**Decision date:** 28 December 2026  
**Repository:** Hall-Alister/orbit

## Technology

- Qt 6.8 or newer, using Qt Quick.
- QML for presentation and keyboard-driven interaction.
- C++20 for simulation and authoritative game rules.
- CMake for configuration, compilation, tests, and packaging integration.
- Standard C++ in the core wherever practical; the simulation must not depend on Qt.

The application uses Qt's CMake integration for QML modules through qt_add_qml_module. QML files and registered C++ QML types are packaged as part of the executable.

## Dependency direction

    QML presentation
          |
          v
    narrow C++ application/interface layer
          |
          v
    Qt-independent simulation core

The dependency direction must not reverse:

- Core code must not include Qt headers or know about QML objects.
- Core code must not read files, draw graphics, or handle keyboard events.
- QML must not calculate authoritative orbital physics or duplicate game rules.
- The application layer translates UI commands into core operations and publishes read-only state for presentation.
- Platform integrations are adapters around the application, never dependencies of the core.

## Initial layout

- src/app/: executable entry point and application-facing Qt adapters.
- src/core/: Qt-independent game/simulation primitives and systems.
- qml/: QML module and main application window.
- qml/components/: reusable presentation components.
- tests/: headless tests for the core.
- docs/: architecture and development notes.

## Simulation performance rules

1. Use a fixed simulation timestep; never make physics depend directly on the display refresh interval.
2. Bound catch-up work after stalls so a suspended window cannot trigger an unbounded update loop.
3. Keep simulation data contiguous and value-oriented where practical.
4. Avoid per-frame heap allocation in hot simulation loops.
5. Separate simulation updates from rendering. QML should render snapshots/interpolated state rather than own physics.
6. Profile before adding threads, object pools, SIMD, or other complexity.
7. Keep deterministic calculations deterministic. Randomness should later be supplied through an explicit seeded source, not hidden global state.

The initial SimulationClock implements only fixed-step scheduling and bounded catch-up. Its constructor replaces invalid timing and step-limit arguments with named safe defaults. The Qt-facing SimulationController owns the clock instance and exposes read-only telemetry to QML. The application update loop will advance it when simulation activity is implemented; the current idle shell does not advance simulation time. Neither class implements orbital physics.

## Testing

The core test target is a plain C++ executable registered with CTest. It does not need a GUI, display server, or Qt Test. Add focused tests alongside each new core system.

The first tests cover vector arithmetic and fixed-step clock behaviour. The GitHub Actions workflow also smoke-tests that the application can load its QML window using Qt's offscreen platform plugin.

These checks validate the foundation only. They do not validate orbital physics, which has not yet been implemented.

## Build

Configure, build, and test with:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/orbit-janitor

Qt development packages for Qt 6.8+ and the Qt Quick Controls / Layouts QML runtime modules must be installed. Exact Arch package names should be checked against current Arch repositories when packaging is added.

## Qt documentation

Implementation patterns were checked against the current Qt 6.12 documentation on 28 December 2026. The project minimum remains Qt 6.8 to retain compatibility with the QTP0004 policy and modern QML module integration.

- Qt Quick: https://doc.qt.io/qt-6/qtquick-index.html
- QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
- QTP0004 and QML subdirectories: https://doc.qt.io/qt-6/qt-cmake-policy-qtp0004.html
- QML singleton registration: https://doc.qt.io/qt-6/qml-singleton.html
- QQmlApplicationEngine and loadFromModule: https://doc.qt.io/qt-6/qqmlapplicationengine.html

## Deliberately deferred

- Orbital equations, units, integrator, and transfer solver.
- Satellite/component domain model.
- Save-file schema and migration strategy.
- Resource and asset pipeline.
- Theme file discovery and Omarchy palette adapter.
- AUR packaging and optional Quickshell integration.
