# Orbit Janitor: current project status

**Last updated:** 28 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## Where the project is now

Orbit Janitor has a working technical foundation, not yet a playable salvage game. The Qt Quick application displays a live Earth-centred orbital preview. The C++ simulation runs independently of the interface, and the same application builds for Qt WebAssembly.

## What exists

- **Simulation clock and orbital dynamics:** bounded fixed-step scheduling (120 Hz default), Earth-centred 2D gravity, caller-supplied thrust acceleration, and velocity-Verlet integration.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where bound.
- **Runtime coordinator:** connects fixed-step scheduling to the orbital simulation and safely faults if integration fails.
- **Transfer pacing:** maps physical transfer duration to configurable real time, capped at 120 seconds. It does not calculate or execute transfers.
- **Thrust physics:** converts caller-supplied force and total mass into acceleration using Newton's second law.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and can apply caller-supplied force and mass to the runtime.
- **Keyboard input:** reusable QML FlightKeyboardHandler maps A/D and H/L to left/right intent. Key-down/up, opposing keys, auto-repeat suppression, and focus-loss clearing are handled. Steering is currently intent-only; it does not apply thrust because force, mass composition, and fuel rules are not yet defined.
- **Component state and inventory:** stores confirmed component families and individual instances, preserving separate rarity, quality, condition, and physical mass fields. Aggregate mass is tracked without inventing slots, recipes, capacity, or compatibility.
- **Satellite assembly:** owns installed component instances, supports install/uninstall transfers to/from loose inventory, counts families, and derives installed mass. Failed transfers preserve both owners.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- **Qt application adapter:** deploy, pause, resume, stow, live telemetry, and keyboard steering-intent exposure.
- **Qt Quick interface:** orbital viewport, telemetry panel, and visible steering status.
- **Automated validation:** native Qt build, app startup smoke test, CTest, QML keyboard tests, WebAssembly build/package checks, and headless Chrome startup smoke test. The QML keyboard tests were added after the latest successful run and are awaiting CI.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario, not a confirmed campaign starting orbit.

## Latest validation

- [Run 52300128025](https://github.com/grepm/orbit/actions/runs/52300128025): passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly on commit `21b6a8a728444f0fcfc1b0b48c9e13403840956b`. Linux configured, built, launched the application, and passed CTest. Browser built the WebAssembly app, verified the complete runtime, passed DOM checks, launched headless Chrome, and uploaded the browser build.
- [Run 52299330830](https://github.com/grepm/orbit/actions/runs/52299330830): previous successful baseline validating mass-accounting and thrust-physics integration.
- The QML keyboard handler has now been extracted into a reusable component with direct key-event tests for both layouts, opposing keys, releases, and focus loss. This new test target has not yet been validated by CI.

The Chrome check confirms Qt startup and rendering-host creation. It does not prove interactive keyboard behaviour in Chrome or on a Chromebook.

## Next implementation

1. Validate the reusable QML keyboard handler with the new Qt Quick Test suite.
2. Define the propulsion/fuel relationship before applying physical thrust: authoritative force, fuel consumption, and component-performance rules remain unresolved.
3. Build a continuous orbital transfer planner. Manual plotting is confirmed, but waypoint-to-orbit mapping, route curve, and transfer solver remain open in DESIGN.md.
4. Execute validated trajectories through the fixed-step runtime and connect transfer pacing.
5. Add debris interception, collection, and the minimum salvage/recovery loop.
6. Add maintenance, base power/upkeep, docking, saving, and campaign progression as separate systems.

## Browser preview

The WebAssembly target reuses the Qt Quick/C++ application rather than maintaining a separate JavaScript frontend. Headless Chrome startup is validated, but interactive browser input, sustained rendering, background-tab timing, and storage still need device-level testing.

The GitHub Pages workflow is manual-only and has not been deployed. Public publishing is separate from CI.

## Pull requests

PR [#11](https://github.com/grepm/orbit/pull/11) is the single cumulative core/browser-validation review against `main`. PRs #1–#10 were closed as superseded; their branches and commits remain. PR #12 remains separate for manual-only Pages deployment. No merge or public deployment has been performed.

## Important limits

- The project is not yet the first playable salvage loop.
- No debris field, collision/docking/capture, fuel system, cargo, base upkeep, campaign save, or narrative progression exists in the current preview.
- Installed components contribute mass, but do not yet derive thrust, power, CPU, scoop, or other performance.
- Steering currently records player intent only. No thrust is applied until propulsion rules are defined.
- Do not invent unresolved gameplay rules to accelerate implementation; DESIGN.md remains authoritative.

## References

- Repository: https://github.com/grepm/orbit
- [Qt 6.8 keyboard input](https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html)
- [Qt 6.8 keyboard focus](https://doc.qt.io/qt-6.8/qtquick-input-focus.html)
- [Qt 6.8 Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)
- [Qt 6.8 TestCase keyboard events](https://doc.qt.io/qt-6.8/qml-qttest-testcase.html)
- [Qt 6.8 WebAssembly](https://doc.qt.io/qt-6.8/wasm.html)
