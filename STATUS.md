# Orbit Janitor: current project status

**Last updated:** 30 December 2026
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)  
**Development roadmap:** [ROADMAP.md](ROADMAP.md)

## Where the project is now

`main` is at `1ab4245` (PR #30), including the Dependabot #22–#25 merges and the Pages hidden-file fix. The local `feature/repeatable-prototype-loop` branch combines Task 2 (`3417a33`) with Task 1 (`3edf48c`) in merge commit `0c4bf20`, with Task 3 docs and Task 4 recovery-feedback work on top. GitHub writes return 403 in this workspace, so the branch is unpushed and GitHub Actions has not run on it. Task 4 validation passed: Qt 6.8.3 native build, 26/26 CTest tests, five-second offscreen startup (exit 124, no QML warnings), fresh Qt WebAssembly build with all five runtime files, and 5 Python helper tests. Exact commands are in `docs/HANDOFF.md` section 3.7. The app includes the playable orbital flight, salvage, station/campaign loop, and live condition telemetry, but is not a complete salvage game. Final balance, base power rules, achievements content, manual plotting, and device/browser inspection remain open.

All salvage and cargo values are labelled engineering placeholders: 400 km deterministic circular capture radius, 20 kg cargo mass limit, a nine-object/65 kg test field, fixed yields, and three passes for large debris. Cargo belongs to the active satellite and is lost on stow/redeploy; docking transfers it to base storage. Passive capture runs during ordinary/manual flight and is paused during an automatic transfer burn while debris continues moving.

Owner review of the browser preview found that debris appeared to travel with the satellite and that time progression felt too slow. Both corrections are implemented in the current project: prototype debris follows crossing orbits and the provisional coast rate is 120x. Final balance values remain open.

The right-side telemetry panel shows the frame, every installed slot part, and the fixed PDU in stable slot order. It displays each condition percentage and uses the core's D-130 warning bands to label damaged, severely damaged, critical, and destroyed parts. These warning thresholds remain provisional and are not final balance.

The station menu shows each recorded lost satellite with its frame variant, time since loss, last-known position/radius, recorded recoverable slot/PDU count, and a hint to recover pieces on ordinary salvage passes during a later flight. Launch feedback reports tracked lost debris, and salvage messages distinguish recovered lost-satellite parts/materials from ordinary wrecks. Completing one record's debris removes only that record; partial recovery keeps it. Existing D-125 degradation and drift placeholders are unchanged.

## What exists

- **Simulation clock and orbital dynamics:** bounded fixed-step scheduling (120 Hz default), Earth-centred 2D gravity, caller-supplied thrust acceleration, and velocity-Verlet integration.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where bound.
- **Runtime coordinator:** connects fixed-step scheduling to the orbital simulation and safely faults if integration fails.
- **Transfer pacing:** maps physical transfer duration to configurable real time, capped at 120 seconds.
- **Transfer execution:** executes caller-authored burn segments continuously, one fixed simulation step at a time. It recalculates mass as fuel is consumed and supports cancellation and fuel-exhaustion aborts. Paced transfer execution connects those steps to measured wall-clock time.
- **Prototype navigation:** supplies two inspectable lateral-arc burn plans (outbound/right and inbound/left) with explicit step counts, fuel estimates, pacing durations, and availability. These are prototype engineering placeholders, not final destinations, balance, route geometry, or waypoints.
- **Cargo hold:** stores raw-material entries and individual component instances under a caller-supplied mass limit in kilograms. Capacity checks are atomic: a recovery chunk either fits completely or cargo and progress stay unchanged.
- **Salvage field:** deterministic passive capture when an object enters a circular capture radius, with release hysteresis (1.10x radius) before that object can count another pass. Fixed per-pass yields are applied transactionally; large debris uses persistent pass progress and remains on orbit without breaking apart or drifting. Completed objects are removed from the field.
- **Prototype salvage field:** deterministic nine-object engineering scenario yielding 65 kg across the eight first-version slot component families plus Scrap Metal, Ordinary Metal, Electronics, Cables, and Insulation. Placeholder values are 400 km capture radius, 20 kg cargo capacity, and three large-debris passes. The field yield exceeds one cargo load; contents and values are D-125 test placeholders, not final salvage rules or balance.
- **Thrust physics:** converts caller-supplied force and total mass into acceleration using Newton's second law.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and can apply caller-supplied force and mass to the runtime.
- **Manual flight:** a fixed-step `ManualFlightController` advances ordinary coasting at a clearly labelled prototype 120x coast time scale, applies sustained A/D or H/L lateral thrust through the existing propulsion controller, consumes propellant per fixed step, and handles neutral coasting, fuel exhaustion, pause, and bounded catch-up.
- **Trajectory visualization:** core sampling returns current orbit paths; private previews simulate each prototype plan without changing the live flight and return the burn arc, final forced orbit, and post-burn orbital elements. The controller publishes these paths and a flight trail to QML.
- **Keyboard input:** reusable QML FlightKeyboardHandler maps A/D and H/L to sustained left/right manual thrust, Space to launch/pause/resume, X to stow, `[` / `]` to select a prototype transfer, Enter to commit, Backspace to abort, R to run an emergency repair, and M to open the station menu while stowed. While docked, the arrow keys or W/S move the station-menu selection, Enter activates, and Escape or Backspace goes back; flight keys and steering are ignored. Key-down/up, opposing keys, auto-repeat suppression, and focus-loss clearing are handled. Manual steering is locked during an active automatic transfer.
- **Component state and inventory:** stores confirmed component families and individual instances, preserving separate rarity, quality, condition, and physical mass fields. Aggregate mass is tracked without inventing slots, recipes, capacity, or compatibility.
- **Satellite assembly:** owns installed component instances, supports install/uninstall transfers to/from loose inventory, counts families, and derives installed mass. Failed transfers preserve both owners.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass without defining hull or fuel values.
- **Propellant storage:** validates caller-defined tank capacity and stored mass; bounded consumption/refill operations reject invalid changes atomically.
- **Fuel-backed propulsion:** applies left/right lateral thrust to the orbital runtime and consumes caller-supplied propellant mass flow for a caller-supplied frame duration. Invalid commands are rejected without mutation; if fuel is insufficient, thrust is cleared so the runtime cannot continue applying an unfunded burn.
- **Qt application adapter:** deploy, pause, resume, stow, live telemetry, manual flight scheduling, propellant state, flight-computer messages, flight trail, orbit and transfer preview paths, post-burn orbit estimates, transfer selection, commit/abort, paced progress, passive salvage capture, cargo tracking, debris contact snapshots, multi-pass progress, and cargo-aware total mass. Cargo mass is included in manual flight and transfer plan/preview mass; stow/redeploy resets cargo and the debris field.
- **Salvage and cargo presentation:** the viewport draws small debris diamonds, large debris squares with pass-progress arcs and in-envelope rings, a dashed green capture envelope, a cargo readout, and legend rows. The telemetry panel shows cargo mass/bar, remaining capacity, an unsecured-cargo warning, material and component entries, capture-radius and passive-scoop notes, debris contacts with distance/detail/in-envelope state, nearest contact, and total satellite mass.
- **Qt Quick interface:** dynamic Canvas orbital viewport with moving satellite, current orbit, highlighted selected transfer arc and predicted orbit, muted alternative plan, flight trail, thrust indicator, debris contacts, capture envelope, legend, and keyboard hint; telemetry panel with flight-computer message strip, propellant gauge, manual/transfer status, predicted post-burn orbit, cargo/salvage section, plan inspection, progress, commit/abort controls, and orbital diagnostics. Panel buttons use `Qt.NoFocus` so keyboard control stays reliable.
- **Automated validation:** native Qt build, app startup smoke test, CTest, QML keyboard tests, WebAssembly build/package checks, headless Chrome startup smoke test, and a real-browser keyboard interaction check through Chrome DevTools. The interaction check verifies deploy, sustained motion, held manual thrust, pause stability, plan selection, commit, progress, abort, and stow via rendered screenshot changes and uploads screenshots as CI diagnostics. Core tests cover cargo capacity/atomicity and salvage capture/pass/cargo-full behavior; application tests cover initial salvage capture, cargo mass effects on thrust, debris motion, and cargo reset on stow.

The preview's 7,000 km circular orbit and nine-object debris field are deterministic engineering test scenarios, not confirmed campaign starting conditions.

## Latest validation

The local `feature/repeatable-prototype-loop` branch contains Task 2 at `3417a33`, Task 1 at `3edf48c`, and their merge at `0c4bf20`, with Task 3 docs and Task 4 recovery feedback on top. Task 4 local verification on 30 December 2026 passed: Qt 6.8.3 native configure/build; full CTest 26/26 (including controller and QML suites); five-second offscreen startup ending with expected exit 124 and no QML warnings; fresh Qt 6.8.3 WebAssembly build with all five runtime files present; and Python helper tests 5/5. Exact commands are in `docs/HANDOFF.md` section 3.7.

`main` remains at `1ab4245` (PR #30), with Dependabot PRs #22–#25 and the Pages hidden-file fix merged. Task 4 is locally verified on `feature/repeatable-prototype-loop`. The latest push attempt and remote state will be reported separately; no GitHub Actions result is claimed unless one is observed for the pushed head. The UI was not visually inspected and real-device browser testing was not performed.

## Next implementation

1. Ask the owner whether the nine-object, 65 kg D-125 salvage scenario is an acceptable temporary engineering fixture; it is not final salvage design or balance.
2. Hold an owner brainstorm on Achievements/Easter eggs, final balance, and base power/upkeep/failure rules.
3. Keep Milestone E manual plotting blocked until cursor/waypoint-to-orbit mapping and route-generation decisions are supplied.
4. Lost-satellite station visibility and recovery attribution are implemented as recorded-data presentation/correctness work; any additional recovery mechanics remain open and require owner decisions.
5. Continue broader Milestone D gameplay with confirmed rules and labelled placeholders only.
## Browser preview

Browser gameplay is a desired delivery outcome for now because Arch Linux is unavailable for testing. The WebAssembly target reuses the Qt Quick/C++ application rather than maintaining a separate JavaScript frontend. The final PR #20 WebAssembly build is available as the `orbit-janitor-webassembly` CI artifact and can be served locally for browser testing. Headless Chrome startup is validated, but interactive browser input, sustained rendering, background-tab timing, and storage still need device-level testing.

The GitHub Pages workflow in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) is manual-only and has not been deployed. Public publishing is separate from CI and needs explicit approval.

## Development roadmap

The project follows the Milestone A–G plan in [ROADMAP.md](ROADMAP.md). `main` is at `1ab4245` (PR #30), including Dependabot PRs #22–#25 and the Pages hidden-file fix. Local feature work on `feature/repeatable-prototype-loop` includes component condition telemetry, the repeatable prototype field, and lost-satellite feedback/correctness. Base upkeep, Achievements and Easter eggs content, final balance, and precision manual trajectory mapping remain open.

## Branch and remote status

`main` is at `1ab4245` (PR #30). Task 1 is `feature/component-condition-panel` at `3edf48c`; Task 2 is `feature/repeatable-prototype-loop` at `3417a33`, with Task 1 merged locally at `0c4bf20`; Task 4 is being committed on the integration branch. No public deployment has been performed; Pages remains manual and approval-gated.

## Important limits

- The project now has a playable flight, salvage/cargo, and integrated base slice, but not a complete salvage game. Docking, cargo unload, campaign save with one backup, station menus, repairs, dismantling, spare-PDU replacement, and lost-satellite recovery are implemented and pass the combined local Qt 6.8.3 build and tests, and the WebAssembly build succeeds locally. GitHub Actions has not run on the unpushed combined head. Achievements and Easter eggs are placeholders only. Active hard-mode crab-claw scoops, base upkeep/power failure rules, narrative progression, and final route planning are not yet implemented in the playable application.
- The deterministic prototype field can now recover every first-version slot component family, so a lost last satellite can be rebuilt from salvaged parts and starter stock. Controller tests cover multiple cargo-limited sorties, unloading, replacement construction/launch, and save/load. Lost-satellite debris remains recoverable once another launch-ready satellite flies. Collisions now damage installed parts through the fixed split (D-129); under the provisional 75/25 shares the frame reaches 0% first, so part destruction and the all-components failure rule rarely occur from collisions alone.
- Salvage capture, cargo, multi-pass progress, and cargo mass effects use labelled placeholder rules. Passive capture is skipped while an automatic transfer burn is running (debris still moves), and cargo is lost when the satellite is stowed or redeployed.
- Installed components contribute mass, but do not yet derive thrust, power, CPU, scoop, or other performance.
- Manual flight applies sustained prototype thrust with labelled placeholder tank, thrust, mass-flow, and non-propellant mass values, and adds a provisional 120x coast time scale for visibility. Final balance, pacing, and component-derived performance remain open.
- Prototype arc plans are not final destinations, route geometry, or waypoint plotting.
- Do not invent unresolved gameplay rules to accelerate implementation; DESIGN.md remains authoritative.

## References

- Repository: https://github.com/grepm/orbit
- [Qt 6.8 keyboard input](https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html)
- [Qt 6.8 keyboard focus](https://doc.qt.io/qt-6.8/qtquick-input-focus.html)
- [Qt 6.8 Quick Test](https://doc.qt.io/qt-6.8/qtquicktest-index.html)
- [Qt 6.8 TestCase keyboard events](https://doc.qt.io/qt-6.8/qml-qttest-testcase.html)
- [Qt 6.8 WebAssembly](https://doc.qt.io/qt-6.8/wasm.html)
