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

`FlightKeyboardHandler.qml` is a reusable QML input adapter. It maps the confirmed A/D and H/L layouts to left/right manual thrust intent through the SimulationController. It tracks key-down and key-up state rather than applying repeated commands on key auto-repeat. If both directions are held, the result is neutral; releasing one key restores the still-held direction. Losing active focus clears all held state so a missed key-release event cannot leave steering stuck.

The handler also maps `Space` to deploy/pause/resume, `X` to stow and reset, `R` to an emergency repair, `M` to open the station menu while stowed or close it at the main screen while docked, `[` and `]` to previous/next prototype transfer selection, Enter to commit, and Backspace to abort; while docked, Up/Down or W/S move the menu, Enter activates, and Escape or Backspace goes back. Commit asks the controller to start the selected explicit prototype burn plan through the paced executor. The handler never edits orbital state. All telemetry-panel buttons use `Qt.NoFocus`, so clicking them does not steal keyboard flight focus.

While coasting, the controller sends held steering intent to the core `ManualFlightController`. That controller advances the orbit with bounded wall-clock catch-up at the provisional 120x prototype coast time scale, delegates thrust acceleration and per-step fuel consumption to the existing `PropulsionController`, and clears thrust when steering is neutral or propellant is exhausted. Manual steering is ignored while a committed automatic transfer is running; committing a transfer clears held steering first.

PropulsionController consumes a caller-supplied propellant mass flow over a caller-supplied frame duration before applying lateral acceleration. The prototype flight slice supplies labelled placeholder tank, force, mass-flow, and non-propellant mass values, plus the provisional 120x coast time scale. Final thruster output, fuel flow, time pacing, mass sources, and component performance remain undefined.

The QML interaction test suite exercises the actual reusable handler component with simulated key events. It covers A/D, H/L, opposing-key resolution, release behaviour, focus-loss clearing, deploy/pause/stow shortcuts, and prototype transfer shortcuts. This is distinct from the headless Chrome startup smoke test, which verifies application startup but does not synthesize browser keyboard events.

## Simulation performance rules

1. Use a fixed simulation timestep; never make physics depend directly on display refresh.
2. Bound catch-up work after stalls so a suspended window cannot trigger an unbounded update loop.
3. Keep simulation data contiguous and value-oriented where practical.
4. Avoid per-frame heap allocation in hot simulation loops.
5. Separate simulation updates from rendering. QML should render snapshots/interpolated state rather than own physics.
6. Profile before adding threads, object pools, SIMD, or other complexity.
7. Keep deterministic calculations deterministic. Randomness should later be supplied through an explicit seeded source, not hidden global state.

The core contains the SimulationClock, OrbitalSimulation, OrbitalDebris, OrbitalRuntime, OrbitalElements, TransferPacing, LateralSteering, ThrustPhysics, FlightCommandController, PropellantTank, PropulsionController, TransferBurnSequence, PacedTransferExecution, PrototypeNavigation, OrbitalTrajectory, ManualFlightController, CargoHold, SalvageField, PrototypeSalvage, ComponentState, ComponentInventory, SatelliteAssembly, and SatelliteMass. These provide fixed-step orbital motion, deterministic debris models, derived two-body diagnostics, caller-supplied lateral thrust conversion, bounded propellant storage, fuel-backed lateral thrust, explicit caller-authored transfer burn execution, paced execution, prototype arc-plan selection, private presentation-path sampling and transfer previews, fixed-step manual flight with sustained thrust, cargo storage with atomic capacity checks, deterministic passive salvage capture with multi-pass progress, prototype salvage settings/field construction, component ownership and mass accounting, and configurable presentation-time pacing. TransferBurnSequence executes only caller-authored steps; PrototypeNavigation supplies fixed prototype arc plans from caller-supplied settings; OrbitalTrajectory samples bound orbits and simulates previews on private copies; neither calculates final routes or waypoints. CargoHold, SalvageField, and PrototypeSalvage define no final capture geometry, probability, capacity, yields, or balance; all prototype values are caller-supplied or labelled placeholders.

Milestone C adds `ComponentCatalog` (typed slot kinds, the eight-slot starter-frame layout, standard-metal and scrap-mix frame variants, provisional first-version part definitions, starter-frame recipes, preparation-kit contents, and repair-material rules) and `BaseCampaign` (unlimited base storage, automatic cargo unload, unlimited hangar, build/install/remove/dismantle, preparation-kit consumption, instant station repairs, one-per-flight emergency repairs on slot parts (the fixed PDU is station-repair only), split speed-based collision damage (frame 75% / installed parts 25%, D-129), destruction at 0% condition, condition warning bands and the all-components-below-10% failure check (D-130), a docking-radius helper, a provisional base drain with warnings, and a provisional line-based campaign serialization for the save layer; the save text also stores campaign time (`TIME`) and lost-satellite debris records (`LOSSSAT`, `LOSTSTATE`, `LOSTPDU`, `LOSTSLOT`, `END_LOSSSAT`), and older saves without those lines still load). The CMake build defines `QT_NO_KEYWORDS` for all targets because the Qt-free core uses `slots` as a struct member name; Qt code uses `Q_SIGNALS`, `Q_SLOTS`, and `Q_EMIT`. All numerical values in these modules are provisional Milestone C placeholders (D-111, D-114, D-115, D-125) and are not final balance. `SimulationController` now wires these modules into the running application: automatic docking inside the station radius with automatic cargo unload and an automatic save plus one backup file, a keyboard-driven station menu model (`stationScreen`, `stationHeader`, `stationMenuItems`, `stationMenuIndex` with `menuUp`/`menuDown`/`menuActivate`/`menuBack`), launch with preparation-kit consumption, station repairs, dismantling, fitting and removing parts in typed slots, spare-PDU build and install, a base-storage panel, emergency repair on slot parts, split speed-based collision damage with per-part condition warnings at 80/50/30% and loss of the satellite at 0% frame condition or when all eight slots and the PDU are below 10% (D-129, D-130), station-only PDU repair (D-131), quit-during-flight satellite loss (D-132), lost-satellite salvage deployment and recovery, and the provisional base-drain warning. QML only presents that model: `StationMenu.qml` renders the menu overlay while docked, `FlightKeyboardHandler.qml` routes menu keys while docked and adds R (emergency repair) and M (station menu while stowed), and `Main.qml` adds SAVE, STATION, NEW RUN, and QUIT top-bar buttons and loads the saved campaign on start. Save files use Qt's application data directory (or the `ORBIT_JANITOR_SAVE_DIR` override used by tests); `campaign.save` is written after the previous save is copied to `campaign.backup`. The in-flight footer also shows `frameConditionText` and `frameConditionPercent`. The controller/QML wiring is covered by native Qt tests, including component-condition and repeatable-loop coverage. The combined local branch passed 26 CTest tests and built for WebAssembly; its commits were not pushed, so GitHub Actions has not run on them. The UI was not visually inspected and real-device browser interaction was not tested.

The read-only `componentConditionEntries` controller property publishes the active frame, installed slot parts in slot order, and fixed PDU with condition percentages and labels from the Qt-free core's `conditionStatusLabel` function. The QML telemetry section only renders those values. Test hooks can set frame, slot-part, and PDU condition directly so warning and destruction states do not depend on rare collision outcomes.

Save files are written atomically with `QSaveFile` into `campaign.save`, and the previous save is rotated into the single `campaign.backup` snapshot with the same atomic replacement. Loading rejects files larger than 1 MiB, validates every field in the Qt-free parser, falls back to the backup snapshot when the primary save is missing or damaged, and reports a new campaign only when neither file is valid. Manual save is refused while an expedition is active. Quitting during an active flight (including closing the window) marks the active satellite as lost debris and saves that before exit (D-132); the next start resumes at the station without it.

Docking opens the Base Storage / Cargo Transfer screen automatically (D-122). The main station menu follows the D-123 order (Hangar, Construction shop, Achievements, Easter eggs, Launch, then the remaining station options), and the Settings placeholder is opened from the top-bar SETTINGS button (D-088); it is refused with a message during an active flight. Both behaviours are covered by controller tests.

`BaseCampaign::lostSatelliteSummaries()` derives read-only station data from each `LostSatelliteRecord` and campaign time: name, frame variant, elapsed time since loss, last-known position/radius, and count of present slot/PDU components. `SimulationController::lostSatelliteEntries` publishes those summaries as QVariant maps; the docked station menu renders the orbit and age with the ordinary-pass recovery hint. Lost debris IDs map to the originating record ID in the controller. A completed salvage event retires only that debris ID, and the record is removed only after no field objects remain for that record. Partial recovery events keep their originating record. No recovery rule is duplicated in QML, and the existing D-125 degradation/drift remains unchanged.

## Supply-chain and repository security

All workflow actions are pinned to full commit SHAs with the release tag in a comment, and `.github/dependabot.yml` opens weekly update pull requests for `github-actions`. The CI workflow uses `permissions: contents: read`; the manual Pages workflow keeps `contents: read` at workflow level, gives the build job only `pages: read`, and gives `pages: write` and `id-token: write` only to the deploy job. CI Chrome smoke servers bind to `127.0.0.1`. `ORBIT_JANITOR_SAVE_DIR` is a documented test and development override; a release build trusts the same user environment as the rest of the application data directory.

## Testing

The CI workflow uses GitHub's Node.js 24-compatible checkout action (v7.0.1) and upload-artifact action (v7.0.2). A per-PR concurrency group cancels superseded runs.

- Core tests are plain C++ and cover vector arithmetic, fixed-step clock behaviour, orbital integration/runtime behaviour, steering direction, transfer pacing, burn-sequence execution, prototype plan availability and pacing, private trajectory previews, manual flight catch-up/fuel/thrust behavior, component state/inventory, satellite assembly, mass accounting, cargo capacity and atomic material/component adds, deterministic salvage capture radius behavior and release hysteresis, multi-pass large-debris progress and cargo-full handling, transactional debris advance, and flight-command-to-runtime integration.
- Application tests use Qt Test with a headless QCoreApplication to check stowed/running/paused state, telemetry, lifecycle transitions, deploy/pause/resume toggle, manual thrust fuel consumption and orbit change, steering lock during transfer, flight trail and preview paths, post-burn orbit estimates, flight-computer messages, prototype transfer selection, paced commit, abort, pause behavior, propellant use, reset, initial salvage capture, cargo presentation and total mass, debris motion, cargo loss on stow, and cargo mass reducing manual thrust acceleration.
- QML tests use Qt Quick Test and an offscreen software backend to exercise actual keyboard events against FlightKeyboardHandler, including the Space and X flight shortcuts, R and M in flight, and the docked station-menu keys (arrows, W/S, Enter, Escape, Backspace, and M to close).
- GitHub Actions smoke-tests application startup with Qt's offscreen platform plugin.
- Combined local validation on 30 December 2026 (merge `0c4bf20` plus documentation state): native Qt 6.8.3 configure/build passed; CTest passed 26/26, including `orbit_app_tests` and `orbit_qml_tests`; a 5-second offscreen startup smoke ended with expected timeout exit 124 and no QML warnings; a fresh Qt 6.8.3 WebAssembly build with Emscripten 3.1.56 produced all five runtime files; Python helper tests passed 5/5. These commits were not pushed, so GitHub Actions did not run on them. Headless Chrome, visual UI inspection, and real-device testing were not performed.
- The browser job builds the same application for WebAssembly, checks all generated runtime files, verifies the DOM, starts the app in headless Chrome, and drives a real-browser keyboard interaction smoke test through Chrome DevTools. That check uses a standard-library WebSocket client, sends live key events for deploy, sustained motion, held manual thrust, pause stability, plan selection, commit, progress, abort, and stow, compares rendered screenshots, and uploads the screenshots as diagnostics.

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

Headless Chrome serves the generated files and checks that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host. A second Chrome DevTools interaction check then sends real browser key events to the loaded Canvas application and verifies visible changes for deploy, sustained coasting, held manual thrust, pause stability, plan selection, paused commit, resumed progress, abort, post-abort coasting, pause again, and stow. It writes screenshots for visual review and fails if a control has no visible effect or if pausing fails to freeze the rendered state. This exercises the actual browser input path and sustained rendering, but still does not cover real Chromebook input feel, background-tab timing, browser storage, or every rendering backend.

Remaining browser device checks include keyboard focus/input feel on real devices, rendering/backend compatibility, simulation timing while a tab is backgrounded, startup/download size, and browser storage. The manual-only GitHub Pages workflow is documented in [BROWSER_PREVIEW.md](BROWSER_PREVIEW.md); public deployment still needs explicit approval.

## Deliberately deferred

- Final transfer trajectory calculation, destination/route solving, manual waypoint mapping, plotting navigation UI, and collision rules. The prototype navigation catalog supplies only two fixed prototype arc burn plans for the current slice; OrbitalTrajectory samples their preview paths on private copies for presentation. These make no final destination, balance, route-geometry, or waypoint decision. TransferBurnSequence executes only caller-authored burn steps. PacedTransferExecution connects those steps to TransferPacing using measured wall-clock deltas, retaining fractional fixed-step credit. Neither class calculates final routes, destinations, waypoints, or trajectory geometry.
- Final salvage rules and economy: final scoop geometry/performance, active hard-mode crab-claw timing, capture probability, cargo capacity and secured storage, material/component yields, large-debris pass counts and object behaviour, wreck recovery, docking, and final component-derived performance. The current deterministic field, 400 km radius, 20 kg capacity, three-pass count, and yields are replaceable placeholders; passive capture is skipped during automatic transfer burns in this prototype.
- Final thruster force curve, fuel mass-flow values, and component-derived propulsion performance. PropulsionController accepts caller-supplied force, mass flow, total mass, and frame duration; it does not define final game balance.
- Actual values and sources for non-component dry mass and propellant mass, fuel capacity/consumption, component slots, compatibility, and derived system performance.
- Manual plotting's waypoint-to-orbital-state mapping, route curve, solver, editing behaviour, and feasibility rules.
- Final save-file schema, migration strategy, and cross-device storage.
- Resource and asset pipeline.
- Theme file discovery and Omarchy palette adapter.
- AUR packaging and optional Quickshell integration.
- Public browser deployment and storage adapter.

## Orbital runtime integration

OrbitalRuntime is the Qt-independent coordinator between the bounded SimulationClock and OrbitalSimulation. It consumes fixed steps and applies the current constant thrust acceleration once per step. Its public simulation time and step count include only successfully integrated steps.

The runtime preserves the last valid orbital state if an integration step fails, enters a faulted state, and refuses further advancement until reset with a valid state. It supports both render-frame accumulation and exact fixed-step advancement for deterministic gameplay sequences. Non-finite thrust inputs are rejected without replacing the previous input. The runtime does not own player input, fuel, mass, collision handling, or route planning. TransferBurnSequence is a separate core layer that drives the runtime using explicit caller-authored burn steps.

## Live orbital preview application adapter

SimulationController owns an OrbitalRuntime configured with a deterministic 7,000 km circular Earth orbit, plus a prototype PropellantTank, ManualFlightController, PacedTransferExecution, and a cached active transfer preview. Deploy starts the runtime and resets the prototype tank, transfer, manual-flight accumulator, trail, and selected plan; pause/resume control wall-clock scheduling without advancing paused time; stow stops scheduling and restores the staged initial state.

The controller builds two prototype transfer plans from the current state, tank, fixed step, and prototype settings. The current engineering placeholders are a 20 kg tank capacity, 10 kg initial propellant, 100 N thrust, 0.02 kg/s mass flow, 100 kg non-propellant mass, 24,000 fixed steps per plan, and a provisional 120x coast time scale for ordinary/manual flight. While deployed and not in an automatic transfer, the controller advances ManualFlightController with measured wall-clock delta, consumes fuel through PropulsionController when steering is held, and coasts when steering is neutral or fuel is empty. Selecting a plan inspects its direction, step count, fuel cost, paced duration, and availability. Commit clears steering, builds a private preview, and starts the plan through PacedTransferExecution; progress and fuel update continuously, and abort cancels the burn while ordinary orbital flight continues. The controller never assigns a new orbital state directly. These values, time scale, and arc labels are not final game balance, pacing, or route decisions.

Presentation paths are refreshed from the controller without QML calculating physics: the current bound orbit is sampled with OrbitalTrajectory; the selected and alternative plans are previewed on private copies of state, tank, and sequence; during a running transfer the cached preview is shown so the displayed burn arc stays stable; and a segmented flight trail records recent positions. Preview refresh is throttled to about 0.5 s during ordinary/manual flight and triggered immediately on selection, commit, abort, and transfer completion. The controller publishes read-only orbital telemetry, flight-computer messages, propellant, preview paths and post-burn elements, transfer progress, and flight status to QML. QML draws a dynamic Earth-centred Canvas viewport with a moving satellite and thrust marker, but does not calculate gravity or modify authoritative simulation state.

This is the Milestone A flight slice. The initial orbit is an engineering test scenario, not a campaign start-state decision.

## Salvage and cargo application adapter

The Milestone B slice adds a core `PrototypeSalvageSettings` (placeholder 400 km capture radius and 20 kg cargo capacity), a `CargoHold`, and a `SalvageField` to `SimulationController`. Deploying resets the deterministic four-object prototype field and clears cargo. On each tick, the controller advances the debris field by the same integrated fixed steps as the satellite, then processes passive capture passes during ordinary/manual flight only. Automatic transfer burns keep cargo and the burn sequence fixed for this prototype while debris still moves.

Capture is deterministic and automatic on entry into the circular capture envelope. An object must leave a 1.10x release radius before it can count another pass. Small objects complete in one pass; large prototype wrecks require three passes and remain on orbit with persistent progress. The next pass chunk is added only if the whole chunk fits cargo; otherwise cargo and progress remain unchanged and a `CargoFull` event is reported. Completed objects are removed from the field. Cargo mass is added to the satellite's non-propellant mass passed to manual flight and to transfer plan/preview construction, so recovered mass changes thrust acceleration and predicted burn mass. Stow/redeploy clears cargo, matching the owner's approved prototype rule that cargo is lost with the active satellite until docking exists.

`updateSalvagePresentation()` publishes read-only debris contact snapshots (position, distance, size class, pass progress, in-envelope state), nearest contact data, cargo material/component entries, and total satellite mass. QML draws small debris diamonds, large debris squares with progress arcs, a dashed capture envelope, cargo readout, and cargo/salvage panels. QML does not own capture rules, cargo capacity, or mass calculations. Capture values, yields, field layout, component quality/condition, and multi-pass count are labelled placeholders and are isolated in `PrototypeSalvage` for replacement.
