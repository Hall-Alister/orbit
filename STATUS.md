# Orbit Janitor: current project status

**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)  
**Development roadmap:** [ROADMAP.md](ROADMAP.md)

## Where the project is now

Orbit Janitor has completed the implementation of **Milestone A — the first playable flight slice**, pending CI and browser validation. It is not yet a playable salvage game. The Qt Quick application now shows a live Earth-centred Canvas viewport with a visibly moving satellite, dynamic zoom, current orbit, flight trail, selected and alternative prototype transfer previews, thrust marker, legend, flight-computer message strip, propellant gauge, and orbital telemetry. A player can deploy, observe, steer with sustained manual thrust, inspect two prototype transfer arcs, commit a burn, watch progress, abort, pause/resume, or stow. The C++ simulation runs independently of the interface, and the same application builds for Qt WebAssembly. Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing.

## What exists

- **Simulation clock and orbital dynamics:** bounded fixed-step scheduling (120 Hz default), Earth-centred 2D gravity, caller-supplied thrust acceleration, and velocity-Verlet integration.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where bound.
- **Runtime coordinator:** connects fixed-step scheduling to the orbital simulation and safely faults if integration fails.
- **Transfer pacing:** maps physical transfer duration to configurable real time, capped at 120 seconds.
- **Transfer execution:** executes caller-authored burn segments continuously, one fixed simulation step at a time. It recalculates mass as fuel is consumed and supports cancellation and fuel-exhaustion aborts. Paced transfer execution connects those steps to measured wall-clock time.
- **Prototype navigation:** supplies two inspectable lateral-arc burn plans (outbound/right and inbound/left) with explicit step counts, fuel estimates, pacing durations, and availability. These are prototype engineering placeholders, not final destinations, balance, route geometry, or waypoints.
- **Thrust physics:** converts caller-supplied force and total mass into acceleration using Newton's second law.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and can apply caller-supplied force and mass to the runtime.
- **Manual flight:** a fixed-step `ManualFlightController` advances ordinary coasting at a clearly labelled prototype 30x coast time scale, applies sustained A/D or H/L lateral thrust through the existing propulsion controller, consumes propellant per fixed step, and handles neutral coasting, fuel exhaustion, pause, and bounded catch-up.
- **Trajectory visualization:** core sampling returns current orbit paths; private previews simulate each prototype plan without changing the live flight and return the burn arc, final forced orbit, and post-burn orbital elements. The controller publishes these paths and a flight trail to QML.
- **Keyboard input:** reusable QML FlightKeyboardHandler maps A/D and H/L to sustained left/right manual thrust, Space to deploy/pause/resume, X to stow, `[` / `]` to select a prototype transfer, Enter to commit, and Backspace to abort. Key-down/up, opposing keys, auto-repeat suppression, and focus-loss clearing are handled. Manual steering is locked during an active automatic transfer.
- **Component state and inventory:** stores confirmed component families and individual instances, preserving separate rarity, quality, condition, and physical mass fields. Aggregate mass is tracked without inventing slots, recipes, capacity, or compatibility.
- **Satellite assembly:** owns installed component instances, supports install/uninstall transfers to/from loose inventory, counts families, and derives installed mass. Failed transfers preserve both owners.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- **Propellant storage:** validates caller-defined tank capacity and stored mass; bounded consumption/refill operations reject invalid changes atomically.
- **Fuel-backed propulsion:** applies left/right lateral thrust to the orbital runtime and consumes caller-supplied propellant mass flow for a caller-supplied frame duration. Invalid commands are rejected without mutation; if fuel is insufficient, thrust is cleared so the runtime cannot continue applying an unfunded burn.
- **Qt application adapter:** deploy, pause, resume, stow, live telemetry, manual flight scheduling, propellant state, flight-computer messages, flight trail, orbit and transfer preview paths, post-burn orbit estimates, transfer selection, commit/abort, and paced progress.
- **Qt Quick interface:** dynamic Canvas orbital viewport with moving satellite, current orbit, highlighted selected transfer arc and predicted orbit, muted alternative plan, flight trail, thrust indicator, legend, and keyboard hint; telemetry panel with flight-computer message strip, propellant gauge, manual/transfer status, predicted post-burn orbit, plan inspection, progress, commit/abort controls, and orbital diagnostics. Panel buttons use `Qt.NoFocus` so keyboard control stays reliable.
- **Automated validation:** native Qt build, app startup smoke test, CTest, QML keyboard tests, WebAssembly build/package checks, headless Chrome startup smoke test, and a real-browser keyboard interaction check through Chrome DevTools. The interaction check verifies deploy, sustained motion, held manual thrust, pause stability, plan selection, commit, progress, abort, and stow via rendered screenshot changes and uploads screenshots as CI diagnostics.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario, not a confirmed campaign starting orbit.

## Latest validation

- PR #19 (Milestone A flight slice, branch `feature/milestone-a-flight`) passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native/QML tests, WebAssembly packaging, DOM checks, headless Chrome startup, and the new real-browser keyboard interaction smoke check with uploaded screenshots: [PR #19](https://github.com/grepm/orbit/pull/19).
- Consolidated `main` at `6338188` passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native tests, WebAssembly packaging, DOM checks, and headless Chrome startup: [run 52465524454](https://github.com/grepm/orbit/actions/runs/52465524454).
- PR #18 passed the same Linux and browser checks, including native/QML tests, WebAssembly packaging, DOM checks, and headless Chrome startup: [run 52467415960](https://github.com/grepm/orbit/actions/runs/52467415960).
- The QML keyboard handler has direct key-event tests for both steering layouts, opposing keys, releases, auto-repeat handling, focus loss, the Space/X flight shortcuts, and the prototype transfer shortcuts.
- The application-layer tests cover manual-thrust fuel use and orbit change, steering lock during transfer, preview paths, flight trail, flight-computer messages, prototype plan selection, commit, paced progress, abort, pause behavior, and reset. The core tests cover manual flight catch-up/fuel/thrust, private trajectory previews, plan validity, explicit burn sequences, and continuous orbit changes without teleporting.
- Orbital integration has a full elliptical-orbit test at the 120 Hz fixed step, checking periapsis, apoapsis, energy drift, angular-momentum drift, and return-position error.

The Chrome startup check confirms Qt loading and rendering-host creation. The separate Chrome DevTools interaction check sends real key events and verifies visible state changes for the complete flight control loop, including pause stability and upload screenshots; it is strong automated browser evidence, but real Chromebook device testing is still recommended for input feel, performance, and background-tab behaviour.

## Next implementation

1. Finish Milestone A validation on Linux, QML tests, WebAssembly packaging, and browser interaction. Real-device interactive Chromebook testing is still needed before browser gameplay is fully claimed.
2. Start Milestone B — salvage and cargo — only after the owner answers the consolidated design questions about scoop capture geometry/behaviour, cargo capacity and ownership, salvage contents/quantities, and multi-pass rules for large debris.
3. Keep the prototype arc catalog, 30x coast time scale, and engineering values replaceable; they do not settle final route geometry, pacing, balance, or manual waypoint mapping.

## Browser preview

Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The WebAssembly target reuses the Qt Quick/C++ application rather than maintaining a separate JavaScript frontend. Headless Chrome startup is validated, but interactive browser input, sustained rendering, background-tab timing, and storage still need device-level testing.

The GitHub Pages workflow in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) is manual-only and has not been deployed. Public publishing is separate from CI and needs explicit approval.

## Development roadmap

The project now follows the Milestone A–G plan in [ROADMAP.md](ROADMAP.md). Milestone A (first playable flight slice) is implemented and validated in automated Linux, QML, and browser checks on PR #19, which is open for review and not merged. Milestone B (salvage and cargo) is next but depends on unresolved design decisions. Precision manual trajectory mapping, advanced route recommendations, base management, and the full campaign remain later work.

## Pull requests

The core and browser stack through PR #18, plus the manual-only Pages workflow files from PR #12, is consolidated into `main` after CI validation. The old stacked branches and the PR #18 feature branch were removed after merge. PR #19 on `feature/milestone-a-flight` contains the Milestone A flight slice and awaits review; it has not been merged. No public deployment has been performed; the Pages workflow still needs explicit approval and Pages configuration.

## Important limits

- The project is not yet the first playable salvage loop; Milestone A delivers flight only.
- Core debris-world, fuel, propulsion, transfer-execution, and prototype-navigation primitives exist. Collision/docking/capture, cargo, base upkeep, campaign save, narrative progression, and final route planning are not yet implemented in the playable application.
- Installed components contribute mass, but do not yet derive thrust, power, CPU, scoop, or other performance.
- Manual flight applies sustained prototype thrust with labelled placeholder tank, thrust, mass-flow, and non-propellant mass values, and adds a provisional 30x coast time scale for visibility. Final balance, pacing, and component-derived performance remain open.
- Prototype arc plans are not final destinations, route geometry, or waypoint plotting.
- Do not invent unresolved gameplay rules to accelerate implementation; DESIGN.md remains authoritative.

## References

- Repository: https://github.com/grepm/orbit
- [Qt 6.8 keyboard input](https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html)
- [Qt 6.8 keyboard focus](https://doc.qt.io/qt-6.8/qtquick-input-focus.html)
- [Qt 6.8 Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)
- [Qt 6.8 TestCase keyboard events](https://doc.qt.io/qt-6.8/qml-qttest-testcase.html)
- [Qt 6.8 WebAssembly](https://doc.qt.io/qt-6.8/wasm.html)
