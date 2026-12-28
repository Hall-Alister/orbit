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

## Current validated foundation

- Bounded fixed-step simulation clock (120 Hz default).
- Earth-centred 2D gravity and caller-supplied thrust integration using velocity-Verlet.
- Derived orbital diagnostics: energy, angular momentum, eccentricity, periapsis, apoapsis, and period when bound.
- Qt-independent orbital runtime connecting the clock and integrator, with fault containment.
- Transfer-time pacing primitive capped at 120 seconds; no transfer solver or execution yet.
- Lateral steering direction primitive; not yet connected to player input and does not choose thrust strength, fuel use, mass conversion, or repeat timing.
- Component inventory: stores individual component instances, supports add/remove, and maintains aggregate physical mass with no arbitrary capacity or slot rules.\n- Component state model: confirmed component families plus separate opaque rarity/definition identifiers, inherent quality, normalised condition, and physical mass. Validation and deterministic tests exist; no rarity tiers, recipes, compatibility, or balance rules are assumed.
- Qt controller with stowed/running/paused states, live preview telemetry, and deploy/pause/resume/stow.
- QML orbital viewport and telemetry panel.
- Native Linux Qt build and CTest.
- Qt 6.8 single-threaded WebAssembly build with complete runtime packaging.
- Headless Chrome startup smoke test.

### Latest CI evidence

[Run 52284383832](https://github.com/grepm/orbit/actions/runs/52284383832) passed both jobs:
- Linux / Qt 6.8: configure, build, application startup smoke test, and tests.
- Browser / Qt 6.8 WebAssembly: toolchain setup, configure, build, complete runtime verification, Python DOM-verifier tests, Chrome startup smoke test, and artifact upload.

The successful browser smoke test checks that the loading spinner is hidden, the application screen is visible, and Qt creates its rendering shadow host inside that screen. It does not validate full gameplay, input, sustained rendering, browser storage, or background-tab timing.

Run [52284361354](https://github.com/grepm/orbit/actions/runs/52284361354) had a passing Linux job but an earlier browser DOM-verifier unit-test failure. It was superseded by the passing run above.

## Core implementation boundaries

The next work should consolidate existing primitives into a coherent flight core:

1. Extend the component inventory into satellite assembly and installed-component ownership, keeping slot compatibility and recipes unresolved.
3. Establish a clear core command interface between player intent and simulation operations.
3. Define and test steering/thrust integration without placing physics in QML.
4. Build a transfer planner that produces continuous trajectories rather than changing altitude or position directly.
5. Execute validated trajectories through the fixed-step runtime and connect transfer pacing.
6. Add debris/interception/salvage systems in accordance with DESIGN.md.
7. Add fuel/mass, base upkeep, docking, persistence, and campaign rules as separate systems.

Do not choose final thrust curves, fuel rates, component slots, salvage capacity, or base failure thresholds without the relevant design decisions.

## Pull request consolidation

PRs #1–#11 currently form a stacked cumulative chain. Their scopes are:

- #1–#6: runtime, orbital dynamics, diagnostics, pacing, runtime integration, and live preview.
- #7: Qt WebAssembly build.
- #8–#9: steering primitive and orbital telemetry.
- #10–#11: complete browser runtime packaging and headless Chrome startup verification.
- #12: separate manual-only GitHub Pages deployment workflow.

The recommended review shape is one cumulative core/validation PR against main, plus a separate Pages deployment PR. The commits must remain preserved when the stack is consolidated. No PR has been merged as part of this update.

## Browser publishing

GitHub Pages is not enabled on the repository at the time of this update. The Pages workflow is manual-only and must not be dispatched until Pages is enabled with GitHub Actions as the source. The public preview is a technical shell, not the playable salvage game.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt Quick: https://doc.qt.io/qt-6/qtquick-index.html
- Qt QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
