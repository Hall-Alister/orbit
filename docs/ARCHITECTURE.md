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
- tests/: headless tests for the core and Qt application adapters.
- docs/: architecture and development notes.

## Simulation runtime

The Qt-facing SimulationController owns the event-loop adapter around the
Qt-independent SimulationClock.

- A QTimer requests periodic updates while a simulation is explicitly running.
- A QElapsedTimer measures actual elapsed wall time with a monotonic clock;
  timer intervals are scheduling requests, not assumed elapsed durations.
- The core clock converts measured frame deltas into bounded fixed steps.
- The controller has explicit stopped, running, and paused states.
- Pausing stops scheduling and invalidates the elapsed-time baseline.
  Resuming establishes a new baseline, so paused time is not simulated.
- Stopping resets the current clock. Starting a new simulation also resets it.
- The idle application remains stopped; no expedition or orbital simulation is
  implied by the presence of this infrastructure.

The timer requests an 8 ms interval and uses Qt::PreciseTimer. Qt does not
guarantee exact wake-up times, so correctness depends on measured elapsed time
and the core clock's catch-up bounds, not on a precise timer cadence.

## Simulation performance rules

1. Use a fixed simulation timestep; never make physics depend directly on the display refresh interval.
2. Bound catch-up work after stalls so a suspended window cannot trigger an unbounded update loop.
3. Keep simulation data contiguous and value-oriented where practical.
4. Avoid per-frame heap allocation in hot simulation loops.
5. Separate simulation updates from rendering. QML should render snapshots/interpolated state rather than own physics.
6. Profile before adding threads, object pools, SIMD, or other complexity.
7. Keep deterministic calculations deterministic. Randomness should later be supplied through an explicit seeded source, not hidden global state.

The SimulationClock implements only fixed-step scheduling and bounded catch-up. The SimulationController supplies Qt event-loop scheduling and exposes read-only telemetry to QML. OrbitalSimulation implements the first Qt-independent orbital dynamics layer, OrbitalElements derives two-body diagnostics from its state, and TransferPacing maps physical transfer durations to bounded player-facing durations. These utilities do not yet execute transfer trajectories or implement collision handling and other gameplay rules.

## Testing

The core tests are plain C++ and do not need a GUI, display server, or Qt Test.
They cover vector arithmetic and fixed-step clock behaviour.

The application-layer test target uses Qt Test with a headless QCoreApplication.
It checks runtime start, pause, resume, stop, and clock-reset behaviour.

GitHub Actions also smoke-tests that the application can load its QML window
using Qt's offscreen platform plugin. These checks validate the foundation only;
they do not validate orbital physics.

## Build

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/orbit-janitor

Qt development packages for Qt 6.8+ and the Qt Quick Controls / Layouts QML
runtime modules must be installed. Exact Arch package names should be checked
against current Arch repositories when packaging is added.

## Qt documentation

Implementation patterns were checked against current Qt documentation on
28 December 2026. The project minimum remains Qt 6.8.

- Qt Quick: https://doc.qt.io/qt-6/qtquick-index.html
- QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
- QTP0004: https://doc.qt.io/qt-6/qt-cmake-policy-qtp0004.html
- QML singleton registration: https://doc.qt.io/qt-6/qml-singleton.html
- QQmlApplicationEngine: https://doc.qt.io/qt-6/qqmlapplicationengine.html
- QTimer: https://doc.qt.io/qt-6/qtimer.html
- QElapsedTimer: https://doc.qt.io/qt-6/qelapsedtimer.html

## Browser delivery: exploratory only

The current confirmed product remains a standalone desktop application. A
browser-accessible edition is an idea worth evaluating because the user
currently has a Chromebook, but no browser release or framework change has
been approved.

To keep that option open:

- Preserve the Qt-independent C++ core and avoid platform APIs in game rules.
- Keep input, rendering, persistence, audio, and platform integration behind
  application-facing interfaces where practical.
- Before choosing a browser strategy, build a small technical spike. Possible
  approaches include a separate web presentation layer reusing a WebAssembly
  build of the core, or a Qt for WebAssembly build. Neither is selected.
- Browser compatibility, keyboard focus, storage quotas, audio policies, and
  graphics backends remain constraints to test; a URL alone does not remove
  compatibility problems.

## Deliberately deferred

- Orbital transfer solver/execution, steering model, and collision rules. TransferPacing supplies the initial configurable presentation-time mapping but is not yet connected to a live transfer.
- Satellite/component domain model.
- Save-file schema and migration strategy.
- Resource and asset pipeline.
- Theme file discovery and Omarchy palette adapter.
- AUR packaging and optional Quickshell integration.
- Browser packaging and deployment.


## Orbital runtime integration

`OrbitalRuntime` is the Qt-independent coordinator between the bounded
`SimulationClock` and `OrbitalSimulation`. It consumes the number of fixed
steps made available by the clock and applies the current constant thrust
acceleration once per step. Its public simulation time and step count include
only successfully integrated steps.

The runtime preserves the last valid orbital state if an integration step
fails, enters a faulted state, and refuses further advancement until reset
with a valid state. Non-finite thrust inputs are rejected without replacing
the previous input. The runtime does not own player input, fuel, mass,
collision handling, route planning, or transfer execution; those remain
separate systems requiring their own design and validation.

The headless orbital-runtime test suite checks fixed-step scheduling,
frame-grouping consistency, thrust application, invalid-input handling,
fault containment, and reset recovery.


## Live orbital preview application adapter

The Qt-facing `SimulationController` owns an `OrbitalRuntime` configured with
a deterministic 7,000 km circular Earth orbit. Deploy starts the runtime;
pause/resume control wall-clock scheduling without advancing paused time;
abort/stow stops scheduling and restores the staged initial state.

The controller passes measured monotonic elapsed time to the runtime and
publishes read-only position, orbital-radius, speed, simulation-time, and
step-count properties to QML. QML renders the Earth-centred orbit and current
satellite position but does not calculate gravity or modify authoritative
simulation state.

This is an application-integration preview, not yet the first playable
salvage loop. It has no steering, transfer planning/execution, debris,
collection, fuel, or maintenance systems. The initial orbit is a test scenario,
not a campaign start-state decision.
