# Development status and handoff

**Last updated:** 28 December 2026 (evening update)  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** `DESIGN.md`  
**Architecture and build rules:** `docs/ARCHITECTURE.md`

This file is the repository-side continuity record. Update it at the end of each substantial implementation phase so work can resume without relying on a chat transcript.

## Product and implementation boundaries

- Product direction: standalone Linux desktop game; Omarchy integration is optional.
- Current implementation: Qt 6.8+ / Qt Quick UI, C++20 Qt-independent core, CMake.
- The core must remain independent of Qt, QML, files, rendering, and input.
- The game uses a 2D Earth-centred hybrid orbital model. It should feel arcade-accessible while retaining orbital paths, inertia, thrust, and continuous transfers.
- Confirmed flight controls are lateral A/D, with H/L accepted as an alternative. W/S are not normal flight controls.
- Manual trajectory plotting is entered with P, uses W/A/D for the plotting cursor, Enter to place waypoints, and Enter twice to finalise/commit.
- Longer physical transfers must take longer in real time, but be accelerated to a player-customisable duration capped at approximately one to two minutes.
- Do not turn unresolved design details into requirements. Check `DESIGN.md` before implementing game rules.

## Current branch and pull-request stack

The following implementation branches are intentionally stacked. All listed PRs remain drafts and must not be merged without explicit user approval.

| PR | Branch | Scope | Base |
|---|---|---|---|
| [#1](https://github.com/grepm/orbit/pull/1) | `feature/simulation-runtime-loop` | Pauseable Qt runtime and fixed-step scheduling | `main` |
| [#2](https://github.com/grepm/orbit/pull/2) | `feature/orbital-dynamics-core` | Earth-centred gravity and thrust integration | PR #1 branch |
| [#3](https://github.com/grepm/orbit/pull/3) | `feature/orbital-elements` | Derived two-body orbital diagnostics | PR #2 branch |
| [#4](https://github.com/grepm/orbit/pull/4) | `feature/transfer-time-pacing` | Configurable physical-to-real transfer duration mapping | PR #3 branch |
| [#5](https://github.com/grepm/orbit/pull/5) | `feature/orbital-runtime-loop` | Connect fixed-step scheduling to orbital integration | PR #4 branch |
| [#6](https://github.com/grepm/orbit/pull/6) | `feature/live-orbital-preview` | Live Qt/QML orbital preview and runtime controls | PR #5 branch |
| [#7](https://github.com/grepm/orbit/pull/7) | `feature/browser-wasm-build` | Qt 6.8 single-threaded WebAssembly build experiment | PR #6 branch |
| [#8](https://github.com/grepm/orbit/pull/8) | `feature/lateral-steering-core` | Qt-independent lateral steering command model and tests | PR #7 branch |
| [#9](https://github.com/grepm/orbit/pull/9) | `feature/orbital-telemetry` | Expose derived orbital elements in the QML telemetry panel | PR #8 branch |
| [#10](https://github.com/grepm/orbit/pull/10) | `fix/wasm-runtime-artifact` | Verify and package all Qt WebAssembly runtime assets | PR #9 branch |
| [#11](https://github.com/grepm/orbit/pull/11) | `test/wasm-chrome-smoke` | Exercise Qt WebAssembly startup in headless Chrome | PR #10 branch |
| [#12](https://github.com/grepm/orbit/pull/12) | `deploy/browser-pages-preview` | Prepare manual-only GitHub Pages preview deployment | PR #11 branch |

Do not retarget or merge the stack casually. Review CI and diffs in dependency order. If a parent PR changes, re-check the descendants.

## Implemented foundation

- `SimulationClock`: bounded fixed-step scheduling, default 120 Hz, bounded frame delta and per-frame catch-up.
- `SimulationController`: Qt event-loop adapter with stopped/running/paused states and measured elapsed wall time.
- `OrbitalSimulation`: Earth-centred two-dimensional point-mass gravity plus caller-supplied constant thrust acceleration, integrated with velocity-Verlet.
- `OrbitalElements`: specific energy, angular momentum, eccentricity, periapsis, and bound-orbit diagnostics.
- `TransferPacing`: monotonic mapping from physical transfer duration to configurable real-time duration, with a hard 120-second ceiling.
- `OrbitalRuntime` (PR #5): headless coordinator that applies orbital integration at fixed steps, tracks successfully integrated time/steps, and faults safely if an integration step fails.
- Live orbital preview (PR #6): deploys a deterministic 7,000 km circular-orbit test scenario, renders Earth and the satellite in QML, and exposes orbital radius, speed, simulation time, and step count. Pause/resume/stow are wired to the runtime.
- PR #6 validation: GitHub Actions run [52256154844](https://github.com/grepm/orbit/actions/runs/52256154844) completed successfully for head `e1eb1ca3c50830652ce5c9798269c8bea7535f5a`, including the native Qt 6.8 build, QML startup smoke test, and CTest suite.
- Browser build experiment (PR #7): adds a separate Qt 6.8 `wasm_singlethread` CI job using Emscripten 3.1.56. It is intended to test whether the existing Qt Quick application can be built for Chrome without a second UI. Browser runtime behaviour and deployment are not yet validated.
- Lateral steering command model (PR #8): maps left/neutral/right to a caller-configured acceleration perpendicular to the satellite's current velocity. The core does not set thrust strength, fuel use, mass conversion, or key-repeat behaviour. Deterministic unit tests cover direction, perpendicularity, magnitude, orientation changes, and invalid input.
- Orbital telemetry (PR #9): exposes eccentricity, periapsis, apoapsis, and orbital period from the existing core calculation through read-only Qt properties and QML labels. Unbound trajectories use explicit availability flags rather than fabricated apoapsis/period values. Controller tests cover the deterministic circular staging orbit.

The current project now has a live orbital preview, but it is not yet the first playable salvage loop. It does not yet have player steering, transfer planning/execution, debris, collection, fuel, mass/component systems, collision handling, campaign persistence, or finished gameplay UI.

## Immediate handoff: PR #9 telemetry and PR #10 browser artifact packaging

PR #9's latest Actions run [52277647553](https://github.com/grepm/orbit/actions/runs/52277647553) passed both jobs for head `90e3eece5e94a4b2b080b0fb62e7becd772db892`: native Qt 6.8 build, QML startup smoke test, CTest, Qt 6.8 WebAssembly build, and browser artifact upload.

Inspection of that uploaded artifact found that it contained only the HTML, Emscripten JavaScript, and Wasm binary. The generated HTML also references Qt's `qtloader.js` and `qtlogo.svg`, which were not included in the artifact. PR #10 adds explicit checks for both runtime assets and includes them in the uploaded artifact. PR #11 adds a headless Chrome launch test: serve the generated output over HTTP, wait for Qt's startup callback to reveal the application canvas, and fail if the page remains on its loading screen. This does not replace interactive Chromebook testing. PR #12 prepares a separate manual-only GitHub Pages workflow. It is not triggered by pushes or PRs; Pages must be enabled and the workflow manually dispatched after explicit approval before anything is published.

PR #7's browser workflow passed in [run 52269003064](https://github.com/grepm/orbit/actions/runs/52269003064). PR #8's native and WebAssembly jobs passed in [run 52269031236](https://github.com/grepm/orbit/actions/runs/52269031236).

PR #6 is validated. GitHub Actions run [52256154844](https://github.com/grepm/orbit/actions/runs/52256154844) passed the native Qt 6.8 build, QML startup smoke test, and CTest suite for its head SHA.

PR #7 adds a browser build job while preserving the desktop job. The Qt 6.8.3 `wasm_singlethread` kit and matching Emscripten 3.1.56 toolchain install successfully. The workflow restores execute permission on the installed `qt-cmake` launcher before configuration. PR #10 strengthens the artifact verification: Qt's generated HTML references `qtloader.js` and `qtlogo.svg`, so both must be present alongside the HTML, application JavaScript, and Wasm binary. A successful compile and complete artifact must be followed by the PR #11 headless Chrome smoke test, then interactive Chromebook testing.

PR #8 adds the first lateral steering command model:

1. Run the corrected `orbit_lateral_steering_tests` target and the complete existing suite.
2. Confirm the native application and browser WebAssembly build both compile with the new core source.
3. Keep PR #8 draft and stacked on PR #7. Do not merge without explicit approval.
4. Do not wire steering to the application until the acceleration magnitude and control-repeat behaviour have an agreed source/configuration. The current model deliberately accepts magnitude from its caller.
5. Once the browser build passes, test keyboard focus/input and rendering in Chrome. Do not duplicate steering physics in QML or JavaScript.

## Previous handoff: PR #5

1. Check the GitHub Actions run for [PR #5](https://github.com/grepm/orbit/pull/5).
2. If compilation or tests fail, fix PR #5 first. Do not start another feature on top of a failing branch.
3. Review `OrbitalRuntime` fault handling and its tests. A fault preserves the last valid orbital state and prevents further advancement until reset.
4. Keep the PR draft and stacked on PR #4. Do not merge without explicit approval.
5. Update this file with the CI result and any follow-up commits.

## Next implementation phases (proposed order, not new design decisions)

1. **Thrust/steering model:** Translate the confirmed hybrid-flight requirements into a small, testable core API. Preserve lateral steering and inertia; do not invent W/S normal flight controls or final thrust curves. Identify any unresolved physics/gameplay choices before locking them.
2. **Orbital transfer planning:** Design and validate a solver that produces a continuous transfer trajectory between orbital paths. Route selection must not teleport the satellite. Manual plotting and computer recommendations are separate input/planning paths.
3. **Transfer execution and pacing integration:** Execute a validated trajectory through the fixed-step runtime. Apply `TransferPacing` to the execution timeline so longer physical transfers remain longer in real time, while respecting the user's configurable maximum of no more than 120 seconds.
4. **Validation scenarios:** Add deterministic tests for representative lower-to-higher and higher-to-lower transfers, conservation/energy behaviour where appropriate, bounded numerical error, invalid trajectories, and interruption/failure behaviour.
5. **Application integration:** Only after core behaviour is stable, expose read-only snapshots and deliberate commands through the Qt application layer and keyboard-driven QML interface.
6. **Gameplay systems:** Add fuel/mass, collisions, debris, collection, components, base upkeep, saving, and campaign systems only after their rules are sufficiently specified in `DESIGN.md`.

## Working rules

- Use GitHub branches and draft PRs; never merge without the user's explicit approval.
- Keep unrelated or potentially breaking work on a separate branch.
- Every PR description should include scope, exclusions, validation evidence, branch/base, and numbered next steps.
- Commit messages/descriptions should explain what changed, why, tests affected, known limitations, and the next safe action.
- Run build and test validation through GitHub Actions because the user currently has only a Chromebook and cannot run the native Qt build locally.
- Never claim a build or test passed until the corresponding Actions result confirms it.
- Consult current Qt documentation when changing Qt APIs. Core-only C++ work should continue to follow the repository architecture and C++20 constraints.
