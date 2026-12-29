# Orbit Janitor: application architecture

**Status:** Initial implementation baseline  
**Decision date:** 28 December 2026  
**Repository:** https://github.com/grepm/orbit

## Technology

- Qt 6.8 or newer, using Qt Quick.
- QML for presentation and keyboard-driven interaction.
- C++20 for simulation and authoritative game rules.
- CMake for configuration, compilation, tests, and packaging integration.
- Standard C++ in the core wherever practical; the simulation must not depend on Qt.

The application uses Qt's CMake integration for QML modules through `qt_add_qml_module`. QML files and registered C++ QML types are packaged as part of the executable.

## Dependency direction

    QML presentation and input
              |
              v
    narrow C++ application/interface layer
              |
              v
    Qt-independent simulation/gameplay core

- Core code must not include Qt headers or know about QML objects.
- Core code must not read files, draw graphics, or handle keyboard events.
- QML must not calculate authoritative orbital physics or duplicate game rules.
- The application layer translates UI commands into core operations and publishes read-only state.
- Platform integrations are adapters around the application, never dependencies of the core.

## Initial layout

- src/app/: executable entry point and application-facing Qt adapters.
- src/core/: Qt-independent simulation/gameplay primitives and systems.
- qml/: QML module and main application window.
- qml/components/: reusable presentation and input components.
- tests/: core, application-adapter, and QML interaction tests.
- docs/: architecture and development notes.

## Simulation runtime

The Qt-facing SimulationController owns the event-loop adapter around the Qt-independent SimulationClock.

- QTimer requests periodic updates while a simulation is explicitly running.
- QElapsedTimer measures actual elapsed wall time with a monotonic clock; timer intervals are scheduling requests, not assumed elapsed durations.
- The core clock converts measured frame deltas into bounded fixed steps.
- The controller has explicit stowed, running, and paused states.
- Pausing stops scheduling and invalidates the elapsed-time baseline. Resuming establishes a new baseline, so paused time is not simulated.
- Stopping resets the current clock. Starting a new simulation also resets it.
- The idle application remains stowed; no expedition or orbital simulation is implied by the presence of this infrastructure.

The timer requests an 8 ms interval and uses Qt::PreciseTimer. Qt does not guarantee exact wake-up times, so correctness depends on measured elapsed time and the core clock's catch-up bounds, not on a precise timer cadence.

## Input handling

`FlightKeyboardHandler.qml` is a reusable QML input adapter. It maps the confirmed A/D and H/L layouts to left/right intent through the SimulationController. It tracks key-down and key-up state rather than applying repeated commands on key auto-repeat. If both directions are held, the result is neutral; releasing one key restores the still-held direction. Losing active focus clears all held state so a missed key-release event cannot leave steering stuck.

The handler does not apply thrust. The core controller can resolve steering intent into acceleration when supplied with a force and total mass. PropulsionController additionally consumes a caller-supplied propellant mass flow over a caller-supplied frame duration before applying lateral acceleration. The project has not yet defined authoritative thruster output, fuel flow, or complete mass sources, so the application still reports steering intent rather than selecting balance values.

The QML interaction test suite exercises the actual reusable handler component with simulated key events. It covers A/D, H/L, opposing-key resolution, release behaviour, and focus-loss clearing. This is distinct from the headless Chrome startup smoke test, which verifies application startup but does not synthesize browser keyboard events.

## Simulation performance rules

1. Use a fixed simulation timestep; never make physics depend directly on display refresh.
2. Bound catch-up work after stalls so a suspended window cannot trigger an unbounded update loop.
3. Keep simulation data contiguous and value-oriented where practical.
4. Avoid per-frame heap allocation in hot simulation loops.
5. Separate simulation updates from rendering. QML should render snapshots/interpolated state rather than own physics.
6. Profile before adding threads, object pools, SIMD, or other complexity.
7. Keep deterministic calculations deterministic. Randomness should later be supplied through an explicit seeded source, not hidden global state.

The core contains the SimulationClock, OrbitalSimulation, OrbitalDebris, OrbitalRuntime, OrbitalElements, TransferPacing, LateralSteering, ThrustPhysics, FlightCommandController, PropellantTank, PropulsionController, TransferBurnSequence, PacedTransferExecution, ComponentState, ComponentInventory, SatelliteAssembly, and SatelliteMass. These provide fixed-step orbital motion, deterministic debris models, derived two-body diagnostics, caller-supplied lateral thrust conversion, bounded propellant storage, fuel-backed lateral thrust, explicit caller-authored transfer burn execution, paced execution, component ownership and mass accounting, and configurable presentation-time pacing. TransferBurnSequence does not calculate trajectories, waypoints, or routes.

## Testing

The CI workflow uses GitHub's Node.js 24-compatible checkout action (v7.0.1) and upload-artifact action (v7.0.2). A per-PR concurrency group cancels superseded runs.

- Core tests are plain C++ and cover vector arithmetic, fixed-step clock behaviour, orbital integration/runtime behaviour, steering direction, transfer pacing and burn-sequence execution, component state/inventory, satellite assembly, mass accounting, and flight-command-to-runtime integration.
- Application tests use Qt Test with a headless QCoreApplication to check stowed/running/paused state, telemetry, and lifecycle transitions.
- QML tests use Qt Quick Test and an offscreen software backend to exercise actual keyboard events against FlightKeyboardHandler.
- GitHub Actions smoke-tests application startup with Qt's offscreen platform plugin.
- The browser job builds the same application for WebAssembly, checks all generated runtime files, verifies the DOM, and starts the app in headless Chrome.

## Build

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/orbit-janitor

Qt development packages for Qt 6.8+ and the Qt Quick Controls / Layouts / Test / Quick Test runtime modules must be installed. Exact Arch package names should be checked against current Arch repositories when packaging is added.

## Qt documentation

Implementation patterns were checked against Qt 6.8 documentation. The project minimum remains Qt 6.8.

- Qt Quick: https://doc.qt.io/qt-6.8/qtquick-index.html
- QML/CMake integration: https://doc.qt.io/qt-6.8/qtqml-cmake-integration.html
- QTP0004: https://doc.qt.io/qt-6.8/qt-cmake-policy-qtp0004.html
- QML singleton registration: https://doc.qt.io/qt-6.8/qml-singleton.html
- QQmlApplicationEngine: https://doc.qt.io/qt-6.8/qqmlapplicationengine.html
- QTimer: https://doc.qt.io/qt-6.8/qtimer.html
- QElapsedTimer: https://doc.qt.io/qt-6.8/qelapsedtimer.html
- Qt Quick Test: https://doc.qt.io/qt-6.8/qtquicktest-index.html
- Qt Quick TestCase: https://doc.qt.io/qt-6.8/qml-qttest-testcase.html

## Browser delivery: Qt for WebAssembly

The primary product remains a standalone Linux desktop application. Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The browser build lets the game be played on devices such as Chromebooks and shares the same Qt Quick/C++ application and core. It does not replace the desktop target.

The browser target compiles the same Qt Quick interface and C++ application adapter to WebAssembly. CI uses the single-threaded `wasm_singlethread` kit. Qt 6.8's WebAssembly binaries are paired with Emscripten 3.1.56. The browser job checks the generated HTML, JavaScript, Wasm binary, Qt loader, and referenced logo before uploading the complete runtime.

Headless Chrome serves the generated files and checks that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host. This verifies startup and rendering-host creation, not full gameplay, keyboard input, sustained rendering, browser storage, or background-tab timing.

Remaining browser device checks include keyboard focus and key handling, rendering/backend compatibility, simulation timing while a tab is backgrounded, startup/download size, and browser storage. The manual-only GitHub Pages workflow is documented in [BROWSER_PREVIEW.md](BROWSER_PREVIEW.md); public deployment still needs explicit approval.

## Deliberately deferred

- Transfer trajectory calculation, route/waypoint mapping, navigation UI, and collision rules. TransferBurnSequence executes only caller-authored burn steps. PacedTransferExecution connects those steps to TransferPacing using measured wall-clock deltas, retaining fractional fixed-step credit. Neither class calculates routes, destinations, waypoints, or trajectory geometry.
- Final thruster force curve, fuel mass-flow values, and component-derived propulsion performance. PropulsionController accepts caller-supplied force, mass flow, total mass, and frame duration; it does not define final game balance.
- Actual values and sources for non-component dry mass and propellant mass, fuel capacity/consumption, component slots, compatibility, and derived system performance.
- Manual plotting's waypoint-to-orbital-state mapping, route curve, solver, editing behaviour, and feasibility rules.
- Save-file schema and migration strategy.
- Resource and asset pipeline.
- Theme file discovery and Omarchy palette adapter.
- AUR packaging and optional Quickshell integration.
- Public browser deployment and storage adapter.

## Orbital runtime integration

OrbitalRuntime is the Qt-independent coordinator between the bounded SimulationClock and OrbitalSimulation. It consumes fixed steps and applies the current constant thrust acceleration once per step. Its public simulation time and step count include only successfully integrated steps.

The runtime preserves the last valid orbital state if an integration step fails, enters a faulted state, and refuses further advancement until reset with a valid state. It supports both render-frame accumulation and exact fixed-step advancement for deterministic gameplay sequences. Non-finite thrust inputs are rejected without replacing the previous input. The runtime does not own player input, fuel, mass, collision handling, or route planning. TransferBurnSequence is a separate core layer that drives the runtime using explicit caller-authored burn steps.

## Live orbital preview application adapter

SimulationController owns an OrbitalRuntime configured with a deterministic 7,000 km circular Earth orbit. Deploy starts the runtime; pause/resume control wall-clock scheduling without advancing paused time; stow stops scheduling and restores the staged initial state.

The controller passes measured monotonic elapsed time to the runtime and publishes read-only orbital telemetry to QML. QML renders the Earth-centred orbit and current satellite position but does not calculate gravity or modify authoritative simulation state.

This is an application-integration preview, not yet the first playable salvage loop. The initial orbit is an engineering test scenario, not a campaign start-state decision.
