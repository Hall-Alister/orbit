# Development status and handoff

**Last updated:** 30 December 2026
**Repository:** https://github.com/grepm/orbit  
**Dashboard:** [STATUS.md](../STATUS.md)  
**Canonical design:** [DESIGN.md](../DESIGN.md)  
**Architecture:** [ARCHITECTURE.md](ARCHITECTURE.md)  
**Roadmap:** [ROADMAP.md](../ROADMAP.md)

## Product and architecture boundaries

- Primary product: standalone Linux desktop game; Arch/AUR is an intended distribution target.
- Omarchy/Quickshell integration is optional.
- Current implementation: Qt 6.8+ / Qt Quick presentation, C++20 authoritative core, CMake.
- Browser target: same Qt Quick/C++ app compiled to WebAssembly. Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing; the standalone Linux desktop remains primary.
- Core remains Qt-independent. QML handles presentation and input; it does not own authoritative physics.
- Gameplay decisions remain governed by DESIGN.md. Do not silently invent unresolved rules.

## Implemented foundation

- Bounded fixed-step simulation clock (120 Hz default).
- Earth-centred 2D gravity and caller-supplied thrust integration using velocity-Verlet.
- Derived orbital diagnostics: energy, angular momentum, eccentricity, periapsis, apoapsis, and period when bound.
- Qt-independent orbital runtime with fault containment.
- Transfer-time pacing capped at 120 seconds; caller-authored burn execution and wall-clock paced execution are implemented. The prototype navigation slice supplies two fixed arc burn plans; final route solving and waypoint navigation UI remain deferred.
- ThrustPhysics converts caller-supplied force and total mass into acceleration using Newton's second law; no thruster curves or fuel rules are defined.
- FlightCommandController stores lateral steering intent and can apply caller-supplied force/mass to OrbitalRuntime.
- Reusable QML FlightKeyboardHandler maps A/D and H/L to sustained manual thrust, Space to deploy/pause/resume, X to stow, and `[` / `]`, Enter, and Backspace to prototype transfer selection, commit, and abort. It tracks key-down/up state, ignores auto-repeat, resolves opposing inputs to neutral, and clears held state on focus loss. Manual steering is locked during an active automatic transfer.
- ManualFlightController advances ordinary flight with bounded fixed-step catch-up at the provisional 120x prototype coast time scale, applies sustained thrust through PropulsionController, consumes propellant per step, and exposes fuel-exhaustion state.
- OrbitalTrajectory samples bound orbits for display and builds private transfer previews (burn arc, final bound orbit, predicted elements) without mutating the active flight. SimulationController publishes preview paths, flight trail, post-burn elements, and flight-computer messages.
- CargoHold core with raw materials and recovered component instances under a caller-supplied placeholder mass limit; adds are atomic and reject invalid or over-capacity changes without mutation.
- SalvageField core with deterministic passive circular capture, release hysteresis (1.10x radius), fixed per-pass yields, persistent multi-pass large-debris progress, whole-chunk cargo-fit checks, transactional advance, and remaining-on-orbit large objects as hazards.
- PrototypeSalvage deterministic nine-object D-125 engineering test scenario (400 km capture radius, 20 kg cargo limit, three large-debris passes, all eight first-version slot families). Its 65 kg total yield exceeds one cargo load; every individual pass fits the cargo limit, and the raw yields cover the provisional preparation-kit and spare-PDU recipes across the scenario.
- Controller salvage integration: passive capture during ordinary/manual flight, debris advance with fixed steps, cargo presentation and total mass including cargo, cargo-aware manual flight and transfer plan/preview mass, cargo-full flight-computer message, and cargo/debris reset on stow or deploy.
- Flight-computer status messages, propellant kg/bar, predicted post-burn orbit, transfer progress, cargo/salvage display, and a dynamic Canvas viewport with satellite movement, current orbit, highlighted selected arc/orbit, muted alternative plan, flight trail, thrust marker, debris markers, pass progress, dashed capture envelope, legend, cargo readout, and keyboard hint.
- Component state model with confirmed families and separate opaque rarity/definition identifiers, inherent quality, normalised condition, and physical mass.
- Controller condition telemetry exposes the frame, installed parts in slot order, and fixed PDU to QML with core-owned D-130 warning/destroyed labels; controller and QML tests cover direct condition hooks and station repair updates.
- Lost-satellite summaries are derived in `BaseCampaign` from recorded loss data and campaign time. The station menu presents each name, frame variant, last-known orbit, age, and recorded slot/PDU piece count; launch and salvage messages distinguish lost-satellite debris. Controller debris IDs retain their originating record identity so partial recovery keeps a record and full recovery removes only the matching record. The existing D-125 lost-satellite degradation/drift placeholders are unchanged.
- Component inventory with individual instances and aggregate mass, without arbitrary capacity or slot rules.
- Satellite assembly with ownership, install/uninstall and inventory transfers, family counts, and installed mass. Rejected transfers preserve both owners.
- Satellite mass aggregation from caller-supplied non-component dry mass, installed component mass, and propellant mass.
- PropellantTank with validated capacity/mass state and bounded, atomic consume/refill operations.
- Tank-backed satellite mass overload that reads validated current propellant mass.
- PropulsionController that applies caller-configured lateral thrust and consumes caller-configured propellant mass flow over a caller-configured frame duration; invalid commands are atomic, and insufficient fuel clears thrust.
- TransferBurnSequence that executes explicit caller-authored burn segments one fixed simulation step at a time, updates total mass as propellant is consumed, and supports completion, cancellation, and fuel-exhaustion abort.
- PacedTransferExecution that drives a caller-authored burn sequence from measured wall-clock time, keeps fractional fixed-step credit, and exposes progress and cancellation.
- PrototypeNavigation that builds two inspectable lateral-arc plans (prototype values and 120x coast scale are replaceable engineering placeholders) (outbound/right and inbound/left) from current state, tank, fixed step, and caller-supplied prototype settings. Each plan exposes steps, duration, fuel estimate, availability, and explicit burn segments. The defaults are labelled engineering placeholders, not final balance or route geometry.
- Qt application adapter with stowed/running/paused states, live telemetry, deploy/pause/resume/stow, steering-intent exposure, prototype tank ownership, transfer selection, commit/abort, and paced progress.
- QML orbital viewport and telemetry panel with flight-computer guidance, manual/transfer thrust status, fuel gauge, plan details, predicted post-burn orbit, progress, commit/abort controls, cargo mass/bar and recovered entries, debris contacts with pass state and nearest contact, unsecured-cargo warning, total mass, orbital diagnostics, and keyboard-first controls (panel buttons use `Qt.NoFocus`).
- Native Linux Qt build, CTest, and app startup smoke test.
- Qt 6.8 single-threaded WebAssembly build, complete runtime packaging, DOM verification, and headless Chrome startup smoke test.

## Latest successful validation

The Task 4 tree on local branch `feature/repeatable-prototype-loop` was verified on 30 December 2026:

- Native configure/build: `cmake -S . -B /tmp/orbit_task4_native -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/tmp/Qt/6.8.3/gcc_64 -DBUILD_TESTING=ON && cmake --build /tmp/orbit_task4_native --parallel 4` — passed.
- `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ctest --test-dir /tmp/orbit_task4_native --output-on-failure` — 26/26 passed, including the Qt controller and QML suites.
- Five-second offscreen startup smoke exited 124 as expected and emitted no QML warnings or errors.
- Fresh Qt 6.8.3 `wasm_singlethread` configure/build with Emscripten 3.1.56 passed; all five runtime files were non-empty.
- `python3 -m unittest discover -s scripts -p 'test_*.py'` — 5/5 passed. `git diff --check` passed.

The commits are local and unpushed because GitHub repository writes return 403 in this workspace. GitHub Actions has not run on this head. No visual UI inspection, browser interaction test, or real-device browser test was performed.

## Next implementation boundaries

1. Owner review whether the nine-object, 65 kg D-125 scenario is acceptable as provisional engineering content.
2. Owner brainstorm: Achievements and Easter eggs content, final balance, and base power/upkeep/failure rules.
3. Milestone E manual plotting remains blocked on owner decisions for cursor/waypoint-to-orbit mapping and route generation.
4. Lost-satellite visibility, feedback, and per-record completion attribution are implemented. Future recovery rules, including rates, tiers, search grids, part-loss behavior, and collision outcomes, remain open in DESIGN.md.
5. Continue broader Milestone D gameplay only from confirmed rules and explicitly provisional values.


## First playable estimate

The current `main` baseline is `1ab4245` (PR #30); the local task branches add component-condition telemetry and the repeatable prototype expedition scenario. Earlier CI results apply only to their recorded commits. Milestone C is implemented with the provisional base drain; actual base power/upkeep/failure rules, final balance, and Achievements/Easter eggs content remain open. The first complete browser prototype remains a narrow end-to-end salvage expedition, not the full campaign. Browser gameplay is desired for now because Arch Linux testing is unavailable. Precision manual trajectory mapping, generated route recommendations, and advanced CPU prediction are later milestones. See [ROADMAP.md](../ROADMAP.md).

## Browser publishing

Browser gameplay is a desired delivery outcome for now, not just an experiment. The manual-only Pages workflow from PR #12 is now included in the consolidated branch and documented in [BROWSER_PREVIEW.md](BROWSER_PREVIEW.md). GitHub Pages is not enabled in the repository settings at the time of this update. The workflow must not be dispatched until Pages is enabled with GitHub Actions as the source and public publishing is explicitly approved. The browser build is a playable flight and salvage prototype, not the complete game.

## Current branches and remote state

`main` is at `1ab4245` (PR #30), including Dependabot PRs #22–#25 and the Pages hidden-file fix. Task 1 (`3edf48c`) and Task 2 (`3417a33`) are combined into Task 2's local branch by merge `0c4bf20`; Task 3 documentation and Task 4 are on `feature/repeatable-prototype-loop`. GitHub writes return 403 in this workspace, so the branch is unpushed and GitHub Actions has not run on it. Combined local validation is listed above. No visual UI inspection or real-device browser test was performed.


## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 keyboard input: https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html
- Qt 6.8 keyboard focus: https://doc.qt.io/qt-6.8/qtquick-input-focus.html
- Qt 6.8 Qt Quick Test: https://doc.qt.io/qt-6.8/qtquicktest-index.html
- Qt 6.8 TestCase keyboard events: https://doc.qt.io/qt-6.8/qml-qttest-testcase.html
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt 6.8 QML/CMake integration: https://doc.qt.io/qt-6.8/qtqml-cmake-integration.html
