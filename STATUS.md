# Orbit Janitor: current project status

**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)  
**Development roadmap:** [ROADMAP.md](ROADMAP.md)

## Where the project is now

Orbit Janitor has a working technical foundation, not yet a playable salvage game. The Qt Quick application displays a live Earth-centred orbital preview with prototype transfer selection and commit controls. The C++ simulation runs independently of the interface, and the same application builds for Qt WebAssembly. Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The core stack through PR #17 adds deterministic orbital debris, bounded propellant storage with tank-backed mass accounting, caller-configured fuel-backed lateral propulsion, continuous burn-sequence execution, and wall-clock paced transfer execution. PR #18 adds a prototype navigation slice on top of that stack.

## What exists

- **Simulation clock and orbital dynamics:** bounded fixed-step scheduling (120 Hz default), Earth-centred 2D gravity, caller-supplied thrust acceleration, and velocity-Verlet integration.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where bound.
- **Runtime coordinator:** connects fixed-step scheduling to the orbital simulation and safely faults if integration fails.
- **Transfer pacing:** maps physical transfer duration to configurable real time, capped at 120 seconds.
- **Transfer execution:** executes caller-authored burn segments continuously, one fixed simulation step at a time. It recalculates mass as fuel is consumed and supports cancellation and fuel-exhaustion aborts. Paced transfer execution connects those steps to measured wall-clock time.
- **Prototype navigation:** supplies two inspectable lateral-arc burn plans (outbound/right and inbound/left) with explicit step counts, fuel estimates, pacing durations, and availability. These are prototype engineering placeholders, not final destinations, balance, route geometry, or waypoints.
- **Thrust physics:** converts caller-supplied force and total mass into acceleration using Newton's second law.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and can apply caller-supplied force and mass to the runtime.
- **Keyboard input:** reusable QML FlightKeyboardHandler maps A/D and H/L to left/right intent. It also maps `[` / `]` to previous/next prototype transfer selection, Enter to commit, and Backspace to abort. Key-down/up, opposing keys, auto-repeat suppression, and focus-loss clearing are handled. Manual steering is still intent-only; committed prototype transfers use explicit burn plans.
- **Component state and inventory:** stores confirmed component families and individual instances, preserving separate rarity, quality, condition, and physical mass fields. Aggregate mass is tracked without inventing slots, recipes, capacity, or compatibility.
- **Satellite assembly:** owns installed component instances, supports install/uninstall transfers to/from loose inventory, counts families, and derives installed mass. Failed transfers preserve both owners.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- **Propellant storage:** validates caller-defined tank capacity and stored mass; bounded consumption/refill operations reject invalid changes atomically.
- **Fuel-backed propulsion:** applies left/right lateral thrust to the orbital runtime and consumes caller-supplied propellant mass flow for a caller-supplied frame duration. Invalid commands are rejected without mutation; if fuel is insufficient, thrust is cleared so the runtime cannot continue applying an unfunded burn.
- **Qt application adapter:** deploy, pause, resume, stow, live telemetry, steering-intent exposure, prototype propellant state, transfer selection, commit/abort, and paced transfer progress.
- **Qt Quick interface:** orbital viewport, telemetry panel with a prototype transfer section, plan inspection, commit/abort controls, progress feedback, and visible steering status.
- **Automated validation:** native Qt build, app startup smoke test, CTest, QML keyboard tests, WebAssembly build/package checks, and headless Chrome startup smoke test. The QML keyboard tests and full-ellipse orbital validation both pass in CI.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario, not a confirmed campaign starting orbit.

## Latest validation

- Consolidated `main` at `6338188` passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native tests, WebAssembly packaging, DOM checks, and headless Chrome startup: [run 52465524454](https://github.com/grepm/orbit/actions/runs/52465524454).
- The QML keyboard handler has direct key-event tests for both steering layouts, opposing keys, releases, auto-repeat handling, focus loss, and the prototype transfer shortcuts.
- The application-layer tests cover prototype plan selection, commit, paced progress, abort, pause behavior, fuel consumption, and reset. The core tests cover plan validity, explicit burn sequences, and continuous orbit changes without teleporting.
- Orbital integration has a full elliptical-orbit test at the 120 Hz fixed step, checking periapsis, apoapsis, energy drift, angular-momentum drift, and return-position error.

PR #18 runs through the same Linux and browser CI jobs. The Chrome check confirms Qt startup and rendering-host creation. It does not prove interactive keyboard behaviour in Chrome or on a Chromebook.

## Next implementation

1. Review and land PR #18 after its Linux and browser checks pass. Its prototype arc catalog is intentionally replaceable and does not settle final route geometry or manual waypoint mapping.
2. Add salvage collection, cargo, docking, and the smallest repeatable expedition loop (PR #19 onward).
3. Follow the staged milestones in [ROADMAP.md](ROADMAP.md); four planned gameplay PRs remain in the nine-PR plan after #11, from #18 through #21.

## Browser preview

Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The WebAssembly target reuses the Qt Quick/C++ application rather than maintaining a separate JavaScript frontend. Headless Chrome startup is validated, but interactive browser input, sustained rendering, background-tab timing, and storage still need device-level testing.

The GitHub Pages workflow in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) is manual-only and has not been deployed. Public publishing is separate from CI and needs explicit approval.

## Development roadmap

The plan after #11 covers nine gameplay PRs from #13 through #21. PRs #13–#17 are consolidated into `main`, PR #18 is active, and #19–#21 remain. The prototype will prove a small end-to-end salvage expedition; precision manual trajectory mapping, advanced route recommendations, and the full campaign are later work. See [ROADMAP.md](ROADMAP.md) for milestones and exit criteria.

## Pull requests

The core and browser stack through PR #17, plus the manual-only Pages workflow files from PR #12, is consolidated into `main` after CI validation. The old stacked branches were removed. PR #18 (`feature/prototype-navigation`) is the active prototype-navigation pull request against `main`. No public deployment has been performed; the Pages workflow still needs explicit approval and Pages configuration.

## Important limits

- The project is not yet the first playable salvage loop.
- Core debris-world, fuel, propulsion, transfer-execution, and prototype-navigation primitives now exist. Collision/docking/capture, cargo, base upkeep, campaign save, narrative progression, and final route planning are not yet implemented in the playable application.
- Installed components contribute mass, but do not yet derive thrust, power, CPU, scoop, or other performance.
- Manual steering remains intent-only. Prototype transfers apply labelled placeholder tank, thrust, mass-flow, and non-propellant mass values; final balance and component-derived performance remain open.
- Prototype arc plans are not final destinations, route geometry, or waypoint plotting.
- Do not invent unresolved gameplay rules to accelerate implementation; DESIGN.md remains authoritative.

## References

- Repository: https://github.com/grepm/orbit
- [Qt 6.8 keyboard input](https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html)
- [Qt 6.8 keyboard focus](https://doc.qt.io/qt-6.8/qtquick-input-focus.html)
- [Qt 6.8 Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)
- [Qt 6.8 TestCase keyboard events](https://doc.qt.io/qt-6.8/qml-qttest-testcase.html)
- [Qt 6.8 WebAssembly](https://doc.qt.io/qt-6.8/wasm.html)
