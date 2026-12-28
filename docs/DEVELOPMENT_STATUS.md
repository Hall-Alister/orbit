# Development status and handoff

**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Dashboard:** [STATUS.md](../STATUS.md)  
**Canonical design:** [DESIGN.md](../DESIGN.md)  
**Architecture:** [ARCHITECTURE.md](ARCHITECTURE.md)  
**Roadmap:** [ROADMAP.md](../ROADMAP.md)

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
- PropellantTank with validated capacity/mass state and bounded, atomic consume/refill operations.
- Tank-backed satellite mass overload that reads validated current propellant mass.
- PropulsionController that applies caller-configured lateral thrust and consumes caller-configured propellant mass flow over a caller-configured frame duration; invalid commands are atomic, and insufficient fuel clears thrust.
- TransferBurnSequence that executes explicit caller-authored burn segments one fixed simulation step at a time, updates total mass as propellant is consumed, and supports completion, cancellation, and fuel-exhaustion abort.
- Qt application adapter with stowed/running/paused states, live telemetry, deploy/pause/resume/stow, and steering-intent exposure.
- QML orbital viewport, telemetry panel, and steering feedback.
- Native Linux Qt build, CTest, and app startup smoke test.
- Qt 6.8 single-threaded WebAssembly build, complete runtime packaging, DOM verification, and headless Chrome startup smoke test.

## Latest successful validation

PR #15 passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly: [push run 52310705244](https://github.com/grepm/orbit/actions/runs/52310705244) and [PR run 52310714838](https://github.com/grepm/orbit/actions/runs/52310714838). PR #16 adds transfer burn execution; its CI is pending.

[Run 52302766765](https://github.com/grepm/orbit/actions/runs/52302766765) passed both jobs on commit `cb9e8a66fda8bfbe9dd621e18378378eebd66622`:
- Linux / Qt 6.8: configure, build, application startup smoke test, and CTest.
- Browser / Qt 6.8 WebAssembly: Emscripten/Qt setup, configure, build, complete runtime verification, DOM verifier tests, Chrome startup smoke test, and artifact upload.

This run validates the QML keyboard handler with real key events for A/D, H/L, opposing keys, key release, and focus-loss clearing. It also validates the complete elliptical-orbit integration test at the 120 Hz fixed step, including orbital extrema and conservation diagnostics.

The Chrome smoke test checks that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host. It does not validate interactive browser input, sustained rendering, storage, or background-tab timing.

## Next implementation boundaries

1. Start PR #13 with orbital debris state, deterministic scenarios, and encounter/proximity queries.
2. Complete PR #15's fuel-backed propulsion validation. Connect the core path to the application only when explicit caller-supplied force, fuel-flow, and mass values can be provided.
3. Build a minimum continuous transfer path for the prototype. Exact cursor/waypoint-to-orbital-state mapping and final route geometry are deliberately deferred until after the first playable prototype.
4. Add debris capture, cargo, docking, and the smallest repeatable salvage loop.
5. Follow the staged milestones and exit criteria in [ROADMAP.md](../ROADMAP.md). Current estimate: approximately six gameplay PRs after #11.

## First playable estimate

The current plan targets approximately eight additional gameplay PRs after #11, provisionally #13–#20. The first playable browser prototype is a narrow end-to-end salvage expedition, not the full campaign. Precision manual trajectory mapping, generated route recommendations, and advanced CPU prediction are later milestones. See [ROADMAP.md](../ROADMAP.md).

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
