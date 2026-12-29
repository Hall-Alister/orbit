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
- ManualFlightController advances ordinary flight with bounded fixed-step catch-up at the provisional 30x prototype coast time scale, applies sustained thrust through PropulsionController, consumes propellant per step, and exposes fuel-exhaustion state.
- OrbitalTrajectory samples bound orbits for display and builds private transfer previews (burn arc, final bound orbit, predicted elements) without mutating the active flight. SimulationController publishes preview paths, flight trail, post-burn elements, and flight-computer messages.
- CargoHold core with raw materials and recovered component instances under a caller-supplied placeholder mass limit; adds are atomic and reject invalid or over-capacity changes without mutation.
- SalvageField core with deterministic passive circular capture, release hysteresis (1.10x radius), fixed per-pass yields, persistent multi-pass large-debris progress, whole-chunk cargo-fit checks, transactional advance, and remaining-on-orbit large objects as hazards.
- PrototypeSalvage deterministic four-object engineering field and settings (400 km capture radius, 20 kg cargo limit, three large-debris passes, materials and component instances from confirmed families). Total field yield is 24.5 kg, exceeding the 20 kg limit; all values are labelled placeholders.
- Controller salvage integration: passive capture during ordinary/manual flight, debris advance with fixed steps, cargo presentation and total mass including cargo, cargo-aware manual flight and transfer plan/preview mass, cargo-full flight-computer message, and cargo/debris reset on stow or deploy.
- Flight-computer status messages, propellant kg/bar, predicted post-burn orbit, transfer progress, cargo/salvage display, and a dynamic Canvas viewport with satellite movement, current orbit, highlighted selected arc/orbit, muted alternative plan, flight trail, thrust marker, debris markers, pass progress, dashed capture envelope, legend, cargo readout, and keyboard hint.
- Component state model with confirmed families and separate opaque rarity/definition identifiers, inherent quality, normalised condition, and physical mass.
- Component inventory with individual instances and aggregate mass, without arbitrary capacity or slot rules.
- Satellite assembly with ownership, install/uninstall and inventory transfers, family counts, and installed mass. Rejected transfers preserve both owners.
- Satellite mass aggregation from caller-supplied non-component dry mass, installed component mass, and propellant mass.
- PropellantTank with validated capacity/mass state and bounded, atomic consume/refill operations.
- Tank-backed satellite mass overload that reads validated current propellant mass.
- PropulsionController that applies caller-configured lateral thrust and consumes caller-configured propellant mass flow over a caller-configured frame duration; invalid commands are atomic, and insufficient fuel clears thrust.
- TransferBurnSequence that executes explicit caller-authored burn segments one fixed simulation step at a time, updates total mass as propellant is consumed, and supports completion, cancellation, and fuel-exhaustion abort.
- PacedTransferExecution that drives a caller-authored burn sequence from measured wall-clock time, keeps fractional fixed-step credit, and exposes progress and cancellation.
- PrototypeNavigation that builds two inspectable lateral-arc plans (prototype values and 30x coast scale are replaceable engineering placeholders) (outbound/right and inbound/left) from current state, tank, fixed step, and caller-supplied prototype settings. Each plan exposes steps, duration, fuel estimate, availability, and explicit burn segments. The defaults are labelled engineering placeholders, not final balance or route geometry.
- Qt application adapter with stowed/running/paused states, live telemetry, deploy/pause/resume/stow, steering-intent exposure, prototype tank ownership, transfer selection, commit/abort, and paced progress.
- QML orbital viewport and telemetry panel with flight-computer guidance, manual/transfer thrust status, fuel gauge, plan details, predicted post-burn orbit, progress, commit/abort controls, cargo mass/bar and recovered entries, debris contacts with pass state and nearest contact, unsecured-cargo warning, total mass, orbital diagnostics, and keyboard-first controls (panel buttons use `Qt.NoFocus`).
- Native Linux Qt build, CTest, and app startup smoke test.
- Qt 6.8 single-threaded WebAssembly build, complete runtime packaging, DOM verification, and headless Chrome startup smoke test.

## Latest successful validation

- Local core-only check on 29 December 2026 (g++ C++20; the sandbox has no Qt, CMake, or Chrome): all 25 core translation units compile and the 22 existing core tests plus new `test_base_campaign` and `test_prototype_salvage` pass. The Qt application, QML tests, and browser checks were not run locally; CI must confirm the full build on the pushed head.
- PR #20 branch now includes the merge of `origin/main` (`ff8b6e9`, with repository agent instructions) and the 29 December design documentation. CI must be re-checked on the new head; the runs below cover earlier commits.
- PR #20 (Milestone B salvage and cargo, branch `feature/milestone-b-salvage`, based on PR #19) passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly jobs on commit `345b6d5` in push [run 52477115027](https://github.com/grepm/orbit/actions/runs/52477115027) and pull-request [run 52477120457](https://github.com/grepm/orbit/actions/runs/52477120457): [PR #20](https://github.com/grepm/orbit/pull/20). These runs include native/QML tests, WebAssembly packaging, DOM checks, headless Chrome startup, the real-browser keyboard interaction check, and artifact upload. Code commit `1230ff9` passed the same checks in [run 52476392359](https://github.com/grepm/orbit/actions/runs/52476392359); downloaded browser screenshots from that run were reviewed: after deploy the flight-computer message reports salvaging the Solar Panel Shard, the viewport shows the satellite with capture envelope and remaining debris, the cargo panel shows 3.50 / 20 KG with Scrap Metal 2.50 KG and Electronics 1.00 KG, the contact list shows three remaining objects, and stowing restores cargo 0.00 / 20 KG and four contacts. Final commit `345b6d5` changes documentation only. PR #20 is open and not merged.
- PR #19 (Milestone A flight slice) passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native/QML tests, WebAssembly packaging, DOM checks, headless Chrome startup, and the real-browser keyboard interaction smoke check with uploaded screenshots: [PR #19](https://github.com/grepm/orbit/pull/19).

The consolidated `main` commit at `6338188` passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly in [run 52465524454](https://github.com/grepm/orbit/actions/runs/52465524454):
- Linux / Qt 6.8: configure, build, application startup smoke test, and CTest.
- Browser / Qt 6.8 WebAssembly: Emscripten/Qt setup, configure, build, complete runtime verification, DOM verifier tests, Chrome startup smoke test, and artifact upload.

The suite covers the QML keyboard handler, including the Space/X flight shortcuts and prototype transfer shortcuts; complete elliptical-orbit integration at the 120 Hz fixed step; and the core application lifecycle. Milestone B adds core tests for cargo capacity and atomic adds, capture-radius behavior and release hysteresis, multi-pass large-debris progress, cargo-full handling, and deterministic field advance, plus controller tests for initial capture, cargo presentation and total mass, debris motion, cargo reset on stow, and cargo mass reducing manual thrust acceleration. PR #18 added direct tests for prototype plan validity, explicit burn sequences, continuous paced commit, propellant use, abort, paused transfer, selection, and reset in [run 52467415960](https://github.com/grepm/orbit/actions/runs/52467415960).

The Chrome startup smoke test checks that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host. The separate Chrome DevTools interaction smoke test sends live key events to the served app and checks visible screenshot changes for deploy, sustained coasting, held manual thrust, pause stability, plan selection, paused commit, resumed transfer progress, abort, post-abort coasting, and stow. Screenshots are uploaded as CI diagnostics. This covers substantial interactive browser behaviour, but not real Chromebook device feel, storage, or background-tab timing.

## Next implementation boundaries

1. Review and merge PR #20 after CI passes on its new head, which includes the merged `origin/main` agent instructions and the 29 December design documentation. Real-device Chromebook validation is still required.
2. Milestone C core started on 29 December 2026: `ComponentCatalog` and `BaseCampaign` implement typed slots, the eight-slot starter frame with standard-metal and scrap-mix variants, provisional part definitions and recipes, unlimited base storage and automatic cargo unload, hangar build/install/remove/dismantle, preparation kit, station and emergency repairs, speed-based collision damage, destruction at 0% condition, docking-radius and base-drain helpers, and provisional campaign serialization (tests: `test_base_campaign`). Next: controller/QML integration for docking, save with one backup snapshot, station menu, hangar, shop, and launch pop-up; then lost-satellite recovery. Base power, upkeep, and failure beyond the provisional drain remain open and must not be invented.
3. Continue the Stage 1 components-and-construction interview before implementing unresolved construction/component rules. The first batch was answered on 29 December 2026 (DESIGN.md D-090 to D-095: framed recipe with chosen parts and material variants that affect durability, typed slots, cables/insulation dual role with metal sheeting consumable-only, separate optional flight controller, first-version scope of core flight plus power dependency, one basic satellite in the hangar after New Run). The second batch was answered on 29 December 2026 (DESIGN.md D-096 to D-101: each frame recipe defines its own typed slots; the shop shows one frame recipe with a material sub-choice; cables and insulation exist as installed instances plus loose consumable stock; minimal role-based component statistics; station repairs plus limited emergency in-flight repair; a fixed preparation kit consumed on launch). The third batch was answered on 29 December 2026 (DESIGN.md D-102 to D-107: core flight and power first-version components; ready-to-fly basic satellite with lowest-quality parts; one starter frame with eight typed slots; emergency in-flight repair limited to one repair per component per flight with a small gain and onboard stock only; satellite-dependent preparation kit; clear repair use per material). The fourth batch was answered on 29 December 2026 (DESIGN.md D-108 to D-113: PDU as a fixed fitting of the starter frame with eight slots kept; preparation kit as a base kit plus a charge per filled slot; player chooses small or large repairs; provisional realistic placeholder statistics marked as not final; three provisional quality levels and three provisional rarity levels; two starter-frame material variants, standard metal and scrap mix). The fifth batch was answered on 29 December 2026 (DESIGN.md D-114 to D-119: provisional realistic construction recipe amounts; scrap-mix frame with both lower maximum condition and higher condition loss per impact; emergency in-flight repair for any installed part except the frame; the base stays safe for the first playable slice; one automatic save plus one backup snapshot; larger storage approach radius than the docking radius). The final batch was answered on 29 December 2026 (DESIGN.md D-120 to D-128: station dismantling with full part recovery plus a frame-material share; instant station repairs on installed components; one station radius with automatic docking and automatic cargo transfer panel, superseding D-119; Achievements and Easter eggs in the main station menu list; launch requires all eight slots filled; realistic provisional values allowed for all remaining open numbers; debris collisions cause speed-based condition loss; a component at 0% condition is destroyed and must be replaced; a very simple provisional base drain with warnings and no failure). The Stage 1 interview is complete for implementation. Remaining design items for a later session: final balance numbers, base power/upkeep/failure rules, save format, and whether the fixed PDU fitting can be repaired when destroyed. The uploaded master design document was not available at the stated path, and Herdr was unavailable in this workspace, so the multi-agent debate could not run for these documentation passes.
4. Follow the Milestone A–G plan and exit criteria in [ROADMAP.md](../ROADMAP.md). Milestone B discrepancies were addressed on 29 December 2026: prototype debris now follows crossing elliptical orbits with different periods so the satellite passes each object once and must orbit around again (`test_prototype_salvage`), and the coast time rate is raised from 30x to a provisional 120x (controller test expectation updated). Keep the prototype arc catalog, 120x coast scale, 400 km capture radius, 20 kg cargo limit, three-pass large-debris count, four-object field, yields, component quality/condition, and engineering values replaceable; they do not fix final capture geometry, manual waypoint mapping, pacing, balance, or route geometry.

## First playable estimate

Milestone A (first playable flight slice) is merged into `main` through PR #19. Milestone B (salvage and cargo) is implemented and validated in automated Linux, QML, and browser CI at `345b6d5` and `ee7a409`; PR #20 is open. Milestone C is partly unblocked by the 29 December owner answers, with base upkeep still open and the Stage 1 interview started. The first complete browser prototype remains a narrow end-to-end salvage expedition, not the full campaign; docking and cargo securing are next. Browser gameplay is desired for now because Arch Linux testing is unavailable. Precision manual trajectory mapping, generated route recommendations, and advanced CPU prediction are later milestones. See [ROADMAP.md](../ROADMAP.md).

## Browser publishing

Browser gameplay is a desired delivery outcome for now, not just an experiment. The manual-only Pages workflow from PR #12 is now included in the consolidated branch and documented in [BROWSER_PREVIEW.md](BROWSER_PREVIEW.md). GitHub Pages is not enabled in the repository settings at the time of this update. The workflow must not be dispatched until Pages is enabled with GitHub Actions as the source and public publishing is explicitly approved. The browser build is a playable flight and salvage prototype, not the complete game.

## Pull request consolidation

PR #19 (Milestone A) is merged into `main` at `a56f1a4`, together with repository agent instructions (`AGENTS.md`). Milestone B remains on `feature/milestone-b-salvage` in open PR #20 and is not merged. The branch has merged `origin/main` and records the 29 December owner decisions; CI must be re-checked on the new head. No public deployment has been performed; Pages still needs to be enabled and the deploy workflow manually dispatched only after explicit approval.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 keyboard input: https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html
- Qt 6.8 keyboard focus: https://doc.qt.io/qt-6.8/qtquick-input-focus.html
- Qt 6.8 Qt Quick Test: https://doc.qt.io/qt-6.8/qtquicktest-index.html
- Qt 6.8 TestCase keyboard events: https://doc.qt.io/qt-6.8/qml-qttest-testcase.html
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt 6.8 QML/CMake integration: https://doc.qt.io/qt-6.8/qtqml-cmake-integration.html
