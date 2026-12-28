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

The SimulationClock implements only fixed-step scheduling and bounded catch-up. The SimulationController supplies Qt event-loop scheduling and exposes read-only telemetry to QML. OrbitalSimulation implements the first Qt-independent orbital dynamics layer, OrbitalElements derives two-body diagnostics from its state, TransferPacing maps physical transfer durations to bounded player-facing durations, LateralSteering maps a left/right command into a caller-configured acceleration perpendicular to current velocity, ThrustPhysics converts caller-supplied force and total mass to acceleration using Newton's second law, FlightCommandController stores player steering intent and applies its resolved acceleration to OrbitalRuntime, ComponentState validates the confirmed component identity/family/rarity/quality/condition/mass fields, ComponentInventory stores component instances and maintains aggregate mass without defining recipes, capacity, or compatibility, and SatelliteAssembly owns the instances installed on one satellite, transfers component instances to/from loose inventory, and exposes installed mass and family counts without defining slots or performance rules. SatelliteMass sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values. The Qt application adapter also exposes read-only orbital-element diagnostics to QML; the calculations remain in the Qt-independent core. These utilities do not yet execute transfer trajectories or implement collision handling and other gameplay rules.

## Testing

The CI workflow uses GitHub's Node.js 24-compatible checkout action (v7.0.1) and upload-artifact action (v7.0.2). A per-PR concurrency group cancels superseded runs so obsolete Qt/Emscripten builds do not consume runner time.


The core tests are plain C++ and do not need a GUI, display server, or Qt Test.
They cover vector arithmetic, fixed-step clock behaviour, orbital integration/runtime behaviour, steering direction, transfer pacing, component-state validation, and component-inventory mass accounting, satellite assembly ownership/mass accounting and inventory transfers, and flight-command-to-runtime integration.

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

## Browser delivery: Qt for WebAssembly spike

The confirmed product direction remains a standalone Linux desktop application.
A browser edition is being evaluated as an additional way to make the game
playable on devices such as Chromebooks; this does not replace the desktop
target or make browser delivery a confirmed release requirement.

The first experiment uses **Qt for WebAssembly** rather than creating a second
web presentation layer. Qt 6.8 documents WebAssembly support for desktop
browsers and lists Qt Qml, Qt Quick, and Qt Quick Controls among the supported
modules. This gives the project a plausible route to reuse the existing QML
interface and C++ application adapter as well as the Qt-independent core.

The initial CI spike targets the single-threaded `wasm_singlethread` kit.
Qt 6.8's WebAssembly binaries are paired with Emscripten 3.1.56. The separate
`browser-wasm` workflow job configures the existing application with the
WebAssembly kit, builds it, checks for the generated HTML/JavaScript/Wasm
files, including the generated HTML container, Emscripten JavaScript and Wasm
binary, Qt's `qtloader.js`, and the generated `qtlogo.svg` referenced by the
HTML shell. CI verifies that each required runtime file exists before
uploading the complete set as one artifact. This is build/package validation
only; it does not yet prove the application runs correctly in Chrome or that
it is ready for public hosting.

Keep the browser build as a separate target and preserve the dependency
direction:

- The simulation/gameplay core remains standard C++ and must not depend on Qt.
- QML remains presentation and input handling; it must not own authoritative
  physics or duplicate game rules.
- Platform-specific persistence, audio, file access, and deployment behaviour
  must be isolated behind application-facing adapters.
- Start with single-threaded WebAssembly. Multithreaded browser builds add
  cross-origin isolation/header requirements that are unnecessary for this
  initial game prototype.

CI now adds a headless Chrome startup smoke test after building the complete
runtime package. It serves the generated files over HTTP and checks that Qt
hides its loading spinner, reveals the application screen, and creates Qt's rendering shadow host inside the application screen. The check passed in GitHub Actions run 52284383832. It verifies Qt startup and rendering-host creation only; it is not proof of full browser compatibility or interactive Chromebook behaviour.

The remaining device test must check Chrome keyboard focus and key handling,
rendering/backend compatibility, simulation timing while a tab is backgrounded,
startup/download size, and browser storage before deciding whether this should
become a supported distribution target.

References:
- Qt 6.8 supported platforms:
  https://doc.qt.io/qt-6.8/supported-platforms.html
- Qt for WebAssembly:
  https://doc.qt.io/qt-6.8/wasm.html
- Qt 6.8.3's matching Emscripten toolchain: 3.1.56.

## Deliberately deferred

- Orbital transfer solver/execution and collision rules. TransferPacing supplies the initial configurable presentation-time mapping but is not yet connected to a live transfer.
- Final thruster force curve, fuel use, and keyboard repeat behaviour. ThrustPhysics implements the unit-correct Newton's second-law conversion from caller-supplied force and total mass; SatelliteMass sums explicitly supplied mass sources; application keyboard mapping is not yet connected.
- The actual values and sources for non-component dry mass and propellant mass, fuel capacity/consumption, component slots, compatibility rules, and derived system performance from installed components.
- Save-file schema and migration strategy.
- Resource and asset pipeline.
- Theme file discovery and Omarchy palette adapter.
- AUR packaging and optional Quickshell integration.
- Browser deployment, runtime testing, and storage adapter.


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
