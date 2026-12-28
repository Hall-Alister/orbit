# Development status and handoff

**Last updated:** 28 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Current dashboard:** [STATUS.md](../STATUS.md)  
**Canonical design:** [DESIGN.md](../DESIGN.md)  
**Architecture:** [ARCHITECTURE.md](ARCHITECTURE.md)

## Product boundaries

- Standalone Linux desktop game is the primary product; Omarchy integration is optional.
- Qt 6.8+ / Qt Quick is the application and presentation layer.
- C++20 is the authoritative, Qt-independent simulation/gameplay core.
- The browser target is an additional delivery experiment using the same Qt Quick and C++ code.
- Gameplay decisions must follow DESIGN.md. Do not silently invent unresolved rules.

## Implemented foundation

- Bounded fixed-step simulation clock (120 Hz default).
- Earth-centred 2D gravity and caller-supplied thrust integration using velocity-Verlet.
- Derived orbital diagnostics: energy, angular momentum, eccentricity, periapsis, apoapsis, and period when bound.
- Qt-independent orbital runtime connecting the clock and integrator, with fault containment.
- Transfer-time pacing primitive capped at 120 seconds; no transfer solver or execution yet.
- ThrustPhysics converts caller-supplied force (newtons) and total mass (kilograms) into acceleration (km/s²) using Newton's second law; it does not define thruster curves or fuel rules.
- FlightCommandController stores lateral steering intent, resolves it against the current orbital state, converts caller-supplied force and total mass into acceleration, and applies it to OrbitalRuntime. It does not handle key bindings, total-mass composition, fuel use, or repeat timing.
- Component state model: confirmed component families plus separate opaque rarity/definition identifiers, inherent quality, normalised condition, and physical mass. No rarity tiers, recipes, compatibility, or balance rules are assumed.
- Component inventory: stores individual component instances, supports add/remove, and maintains aggregate physical mass without arbitrary capacity or slot rules.
- Satellite assembly: owns installed component instances, supports install/uninstall and transfers to/from loose inventory, counts component families, and derives installed component mass without slot, compatibility, or recipe assumptions. Failed transfers preserve both owners.
- Satellite mass accounting: sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- Qt controller with stowed/running/paused states, live preview telemetry, and deploy/pause/resume/stow.
- QML orbital viewport and telemetry panel.
- Native Linux Qt build and CTest.
- Qt 6.8 single-threaded WebAssembly build with complete runtime packaging.
- Headless Chrome startup smoke test.

The component-state and component-inventory suites passed in [run 52288252210](https://github.com/grepm/orbit/actions/runs/52288252210), alongside the existing native and browser checks.

## Latest browser validation

[Run 52284383832](https://github.com/grepm/orbit/actions/runs/52284383832) passed both jobs:
- Linux / Qt 6.8: configure, build, application startup smoke test, and tests.
- Browser / Qt 6.8 WebAssembly: toolchain setup, configure, build, complete runtime verification, Python DOM-verifier tests, Chrome startup smoke test, and artifact upload.

The successful browser smoke test checks that the loading spinner is hidden, the application screen is visible, and Qt creates its rendering shadow host inside that screen. It does not validate full gameplay, input, sustained rendering, browser storage, or background-tab timing.

## Core implementation boundaries

The next work should consolidate existing primitives into a coherent game core:

1. Connect application keyboard input to FlightCommandController, keeping key mapping in the app layer and physics in the core. Do not invent key-repeat timing or thruster curves.
2. Define the fuel/propulsion relationship; the core now converts caller-supplied force and total mass into acceleration, but fuel use and component performance remain unresolved.
3. Build a transfer planner that produces continuous trajectories rather than changing altitude or position directly.
4. Execute validated trajectories through the fixed-step runtime and connect transfer pacing.
5. Add debris/interception/salvage systems in accordance with DESIGN.md.
6. Add fuel/mass, base upkeep, docking, persistence, and campaign rules as separate systems.

Do not choose final thrust curves, fuel rates, component slots, salvage capacity, or base failure thresholds without the relevant design decisions.

## Pull request consolidation

PR #11 is the single cumulative core and browser-validation PR against `main`, containing the history and changes previously represented by PRs #1–#10. PRs #1–#10 have been closed as superseded; their branches and commits have not been deleted. PR #12 remains a separate manual-only GitHub Pages deployment PR based on `test/wasm-chrome-smoke`. It is currently marked as having merge conflicts and needs its branch refreshed against the updated core branch before it can be considered reviewable. No PR has been merged.

## Browser publishing

GitHub Pages is not enabled on the repository at the time of this update. The Pages workflow is manual-only and must not be dispatched until Pages is enabled with GitHub Actions as the source. The public preview is a technical shell, not the playable salvage game.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt Quick: https://doc.qt.io/qt-6/qtquick-index.html
- Qt QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
