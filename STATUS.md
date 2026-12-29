# Orbit Janitor: current project status

**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)  
**Development roadmap:** [ROADMAP.md](ROADMAP.md)

## Where the project is now

Orbit Janitor has a working technical foundation, not yet a playable salvage game. The Qt Quick application displays a live Earth-centred orbital preview. The C++ simulation runs independently of the interface, and the same application builds for Qt WebAssembly. Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The core stack through PR #17 adds deterministic orbital debris, bounded propellant storage with tank-backed mass accounting, caller-configured fuel-backed lateral propulsion, continuous burn-sequence execution, and wall-clock paced transfer execution.

## What exists

- **Simulation clock and orbital dynamics:** bounded fixed-step scheduling (120 Hz default), Earth-centred 2D gravity, caller-supplied thrust acceleration, and velocity-Verlet integration.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where bound.
- **Runtime coordinator:** connects fixed-step scheduling to the orbital simulation and safely faults if integration fails.
- **Transfer pacing:** maps physical transfer duration to configurable real time, capped at 120 seconds.
- **Transfer execution:** executes caller-authored burn segments continuously, one fixed simulation step at a time. It recalculates mass as fuel is consumed and supports cancellation and fuel-exhaustion aborts. Paced transfer execution connects those steps to measured wall-clock time. It does not calculate final routes or waypoints.
- **Thrust physics:** converts caller-supplied force and total mass into acceleration using Newton's second law.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and can apply caller-supplied force and mass to the runtime.
- **Keyboard input:** reusable QML FlightKeyboardHandler maps A/D and H/L to left/right intent. Key-down/up, opposing keys, auto-repeat suppression, and focus-loss clearing are handled. Steering is currently intent-only; it does not apply thrust because force, mass composition, and fuel rules are not yet defined.
- **Component state and inventory:** stores confirmed component families and individual instances, preserving separate rarity, quality, condition, and physical mass fields. Aggregate mass is tracked without inventing slots, recipes, capacity, or compatibility.
- **Satellite assembly:** owns installed component instances, supports install/uninstall transfers to/from loose inventory, counts families, and derives installed mass. Failed transfers preserve both owners.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- **Propellant storage:** validates caller-defined tank capacity and stored mass; bounded consumption/refill operations reject invalid changes atomically.
- **Fuel-backed propulsion:** applies left/right lateral thrust to the orbital runtime and consumes caller-supplied propellant mass flow for a caller-supplied frame duration. Invalid commands are rejected without mutation; if fuel is insufficient, thrust is cleared so the runtime cannot continue applying an unfunded burn.
- **Qt application adapter:** deploy, pause, resume, stow, live telemetry, and keyboard steering-intent exposure.
- **Qt Quick interface:** orbital viewport, telemetry panel, and visible steering status.
- **Automated validation:** native Qt build, app startup smoke test, CTest, QML keyboard tests, WebAssembly build/package checks, and headless Chrome startup smoke test. The QML keyboard tests and full-ellipse orbital validation both pass in CI.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario, not a confirmed campaign starting orbit.

## Latest validation

- PR #15 passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly: [push run 52310705244](https://github.com/grepm/orbit/actions/runs/52310705244) and [PR run 52310714838](https://github.com/grepm/orbit/actions/runs/52310714838).
- PR #16 passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native tests, WebAssembly packaging, DOM checks, and headless Chrome startup: [run 52312517719](https://github.com/grepm/orbit/actions/runs/52312517719).

- [Run 52302766765](https://github.com/grepm/orbit/actions/runs/52302766765): passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly on commit `cb9e8a66fda8bfbe9dd621e18378378eebd66622`. It validates the extracted QML keyboard handler tests and a full elliptical revolution, in addition to the native build, CTest, WebAssembly build/package checks, DOM checks, and headless Chrome startup.
- [Run 52299330830](https://github.com/grepm/orbit/actions/runs/52299330830): previous successful baseline validating mass-accounting and thrust-physics integration.
- The QML keyboard handler has direct key-event tests for both layouts, opposing keys, releases, auto-repeat handling, and focus loss.
- Orbital integration now has a full elliptical-orbit test at the 120 Hz fixed step, checking periapsis, apoapsis, energy drift, angular-momentum drift, and return-position error.

The Chrome check confirms Qt startup and rendering-host creation. It does not prove interactive keyboard behaviour in Chrome or on a Chromebook.

## Next implementation

1. Build PR #18: a small prototype navigation layer that supplies explicit transfer burn sequences and a player-facing select/commit flow, while keeping final manual waypoint mapping and route geometry open.
2. Add salvage collection, cargo, docking, and the smallest repeatable expedition loop.
3. Follow the staged milestones in [ROADMAP.md](ROADMAP.md); the current estimate is nine gameplay PRs after #11, targeting PR #21.

## Browser preview

Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The WebAssembly target reuses the Qt Quick/C++ application rather than maintaining a separate JavaScript frontend. Headless Chrome startup is validated, but interactive browser input, sustained rendering, background-tab timing, and storage still need device-level testing.

The GitHub Pages workflow in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) is manual-only and has not been deployed. Public publishing is separate from CI and needs explicit approval.

## Development roadmap

The first playable browser prototype is currently estimated at approximately nine additional gameplay PRs after #11 (targeting #21). The prototype will prove a small end-to-end salvage expedition; precision manual trajectory mapping, advanced route recommendations, and the full campaign are later work. See [ROADMAP.md](ROADMAP.md) for milestones and exit criteria.

## Pull requests

The core and browser stack through PR #17, plus the manual-only Pages workflow files from PR #12, is consolidated into `main` after CI validation. Earlier stacked branches are superseded. No public deployment has been performed; the Pages workflow still needs explicit approval and Pages configuration.

## Important limits

- The project is not yet the first playable salvage loop.
- Core debris-world, fuel, propulsion, and transfer-execution primitives now exist in the stack through PR #17. Collision/docking/capture, cargo, base upkeep, campaign save, and narrative progression are not yet implemented in the playable application.
- Installed components contribute mass, but do not yet derive thrust, power, CPU, scoop, or other performance.
- The core can now apply caller-configured fuel-backed lateral thrust. The Qt application still exposes steering intent rather than selecting final force, mass-flow, and mass values.
- Do not invent unresolved gameplay rules to accelerate implementation; DESIGN.md remains authoritative.

## References

- Repository: https://github.com/grepm/orbit
- [Qt 6.8 keyboard input](https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html)
- [Qt 6.8 keyboard focus](https://doc.qt.io/qt-6.8/qtquick-input-focus.html)
- [Qt 6.8 Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)
- [Qt 6.8 TestCase keyboard events](https://doc.qt.io/qt-6.8/qml-qttest-testcase.html)
- [Qt 6.8 WebAssembly](https://doc.qt.io/qt-6.8/wasm.html)
