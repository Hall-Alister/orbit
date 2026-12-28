# Development status and handoff

**Last updated:** 28 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Dashboard:** [STATUS.md](../STATUS.md)  
**Canonical design:** [DESIGN.md](../DESIGN.md)  
**Architecture:** [ARCHITECTURE.md](ARCHITECTURE.md)

## Product and architecture boundaries

- Primary product: standalone Linux desktop game; Arch/AUR is an intended distribution target.
- Omarchy/Quickshell integration is optional.
- Current implementation: Qt 6.8+ / Qt Quick presentation, C++20 authoritative core, CMake.
- Browser target: same Qt Quick/C++ app compiled to WebAssembly, an additional delivery experiment.
- Core remains Qt-independent. QML handles presentation and input; it does not own authoritative physics.
- Gameplay decisions remain governed by DESIGN.md. Do not silently invent unresolved rules.

## Implemented foundation

- Bounded fixed-step simulation clock (120 Hz default).
- Earth-centred 2D gravity and caller-supplied thrust integration using velocity-Verlet.
- Derived orbital diagnostics: energy, angular momentum, eccentricity, periapsis, apoapsis, and period when bound.
- Qt-independent orbital runtime with fault containment.
- Transfer-time pacing primitive capped at 120 seconds; no transfer solver or execution yet.
- ThrustPhysics converts caller-supplied force and total mass into acceleration using Newton's second law; no thruster curves or fuel rules are defined.
- FlightCommandController stores lateral steering intent and can apply caller-supplied force/mass to OrbitalRuntime.
- Reusable QML FlightKeyboardHandler maps A/D and H/L to left/right. It tracks key-down/up state, ignores auto-repeat, resolves opposing inputs to neutral, and clears held state on focus loss. The app displays intent only; no physical thrust is applied yet.
- Component state model with confirmed families and separate opaque rarity/definition identifiers, inherent quality, normalised condition, and physical mass.
- Component inventory with individual instances and aggregate mass, without arbitrary capacity or slot rules.
- Satellite assembly with ownership, install/uninstall and inventory transfers, family counts, and installed mass. Rejected transfers preserve both owners.
- Satellite mass aggregation from caller-supplied non-component dry mass, installed component mass, and propellant mass.
- Qt application adapter with stowed/running/paused states, live telemetry, deploy/pause/resume/stow, and steering-intent exposure.
- QML orbital viewport, telemetry panel, and steering feedback.
- Native Linux Qt build, CTest, and app startup smoke test.
- Qt 6.8 single-threaded WebAssembly build, complete runtime packaging, DOM verification, and headless Chrome startup smoke test.

## Latest successful validation

[Run 52300128025](https://github.com/grepm/orbit/actions/runs/52300128025) passed both jobs on commit `21b6a8a728444f0fcfc1b0b48c9e13403840956b`:
- Linux / Qt 6.8: configure, build, application startup smoke test, and CTest.
- Browser / Qt 6.8 WebAssembly: Emscripten/Qt setup, configure, build, complete runtime verification, DOM verifier tests, Chrome startup smoke test, and artifact upload.

This run validates the keyboard-intent application adapter and the browser build. It does not test actual key events in QML. A dedicated Qt Quick Test target has now been added for A/D, H/L, opposing keys, key release, and focus-loss clearing; the next CI run must validate it.

The Chrome smoke test checks that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host. It does not validate interactive browser input, sustained rendering, storage, or background-tab timing.

## Next implementation boundaries

1. Validate the QML keyboard component using the new Qt Quick Test suite. Then investigate real Chrome/Chromebook keyboard focus as a separate browser test.
2. Define propulsion force, fuel consumption, and component-performance relationships before applying physical thrust. Do not invent thrust curves or fuel rates.
3. Build a continuous orbital transfer planner. Manual plotting is confirmed, but the mapping from cursor/waypoints to orbital states, route curve, solver, and feasibility handling remain unresolved.
4. Execute validated transfer trajectories through the fixed-step runtime and connect transfer pacing.
5. Add debris/interception/capture/salvage systems according to DESIGN.md.
6. Add component wear/repair, fuel/mass, base upkeep, docking, persistence, and campaign rules as separate testable layers.

## Browser publishing

GitHub Pages is not enabled in the repository settings at the time of this update. PR #12 remains manual-only and must not be dispatched until Pages is enabled with GitHub Actions as the source. The browser build is a technical preview, not the playable salvage game.

## Pull request consolidation

PR #11 is the single cumulative core and browser-validation PR against `main`, containing the work previously represented by PRs #1–#10. Those PRs are closed as superseded; branches and commits remain. PR #12 is separate for manual-only GitHub Pages deployment and needs its branch refreshed against the updated core before it is reviewable. No PR has been merged.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 keyboard input: https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html
- Qt 6.8 keyboard focus: https://doc.qt.io/qt-6.8/qtquick-input-focus.html
- Qt 6.8 Qt Quick Test: https://doc.qt.io/qt-6.8/qtquicktest-index.html
- Qt 6.8 TestCase keyboard events: https://doc.qt.io/qt-6.8/qml-qttest-testcase.html
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt 6.8 QML/CMake integration: https://doc.qt.io/qt-6.8/qtqml-cmake-integration.html
