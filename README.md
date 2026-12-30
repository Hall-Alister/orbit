# Orbit Janitor

A keyboard-first orbital salvage and maintenance game. The primary product is a standalone Linux desktop game. A playable browser build is also a desired delivery outcome for now because Arch Linux is not available for testing.

The current plain-language project dashboard is [STATUS.md](STATUS.md). The canonical gameplay specification and decision register is in [DESIGN.md](DESIGN.md). The technical architecture is documented in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and the current implementation handoff is in [docs/DEVELOPMENT_STATUS.md](docs/DEVELOPMENT_STATUS.md).

## Project status

`main` is at `1ab4245` (PR #30), including Dependabot PRs #22–#25 and the Pages hidden-file fix. The local branch `feature/repeatable-prototype-loop` combines Task 2 (`3417a33`) and Task 1 (`3edf48c`) in merge `0c4bf20`, with Task 3 documentation and Task 4 recovery-feedback work on top. It is not pushed: GitHub repository writes return 403 in this workspace, so GitHub Actions has not run on these commits. The Task 4 combined local Qt/native build, CTest, startup, WebAssembly packaging, and Python checks passed; see `docs/HANDOFF.md` section 3.7 for exact commands. This is not yet a complete salvage game. `DESIGN.md` remains authoritative for confirmed and unresolved decisions.

The repository contains a playable orbital flight and salvage slice built on a Qt-independent orbital dynamics core: a live Earth-centred Canvas viewport with a visible moving satellite, flight trail, orbit paths, selected/other prototype transfer previews, debris contacts, and a capture envelope; keyboard-only deploy, pause, resume, stow, manual thrust, transfer selection, commit, and abort; passive scoop collection with cargo mass, fixed multi-pass recovery for large debris, and recovered materials/components; a flight-computer status panel; propellant, cargo, debris, and orbit telemetry; bounded propellant storage; fuel-backed lateral propulsion; continuous paced transfer execution; a prototype navigation catalog; a satellite component assembly with inventory transfers; and explicit satellite mass accounting. The integrated station loop includes docking, cargo unload, save/backup, the keyboard-driven station menu, repairs, dismantling, spare-PDU replacement, lost-satellite recovery, collision wear, and provisional base drain. The station menu now shows recorded lost satellites, their last-known orbit and time since loss, and the ordinary salvage-pass recovery hint; launch and salvage messages identify lost-satellite material. Recovery removal is attributed to the originating record. The telemetry panel also lists the frame, installed slot parts, and fixed PDU with live condition percentages and core-classified warning/destroyed labels. The native Qt application builds and has automated startup and test coverage. The same application also builds for Qt WebAssembly. CI has historically included headless Chrome and keyboard checks on pushed commits; the current local commits have no CI result, and no visual UI inspection or real-device browser testing was performed for them.

All salvage and cargo values in this slice are clearly labelled engineering placeholders: a deterministic 400 km capture radius, a 20 kg cargo mass limit, a nine-object test field, fixed material/component yields, and a fixed three-pass count for large debris. The scenario yields 65 kg across all its passes, so it takes multiple cargo loads. It now includes all eight first-version slot part families and enough raw materials for the provisional preparation-kit and spare-PDU recipes. These are D-125 engineering test contents, not final salvage rules or balance. Cargo belongs to the active satellite and unloads automatically into unlimited base storage on docking; cargo is still lost when the satellite is stowed or redeployed. Passive capture is processed during ordinary or manual flight; an automatic transfer burn keeps the current cargo and burn sequence fixed while debris still moves. Prototype debris follows crossing orbits so the player meets each object once per orbit, and the provisional coast rate is 120x.

Browser gameplay is a desired delivery outcome for now. CI checks the complete Qt runtime package and has passed a headless Chrome startup smoke test. Interactive testing on a real Chrome/Chromebook device is still required before browser gameplay can be claimed complete. A manual-only Pages workflow is prepared in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md); it has not been deployed.

## Repository layout

- `src/core/` — Qt-independent C++20 simulation and campaign core.
- `src/app/` — Qt adapter (`SimulationController`) and entry point.
- `qml/` — presentation layer; `qml/components/` holds reusable UI and keyboard input.
- `tests/` — core, controller, and QML tests.
- `docs/` — architecture, browser preview, development notes, and the repository health review.
- `.github/workflows/` — Linux and WebAssembly CI, and the manual Pages workflow.
- `scripts/` — CI browser smoke helpers and their tests.
- `tools/` — local, untracked helper binaries (ignored by Git).

The old Quickshell prototype files (`BarWidget.qml`, `GameView.qml`, `Panel.qml`, `OrbitModel.js`, `manifest.json`) and the stale design backups were removed from the repository root on 30 December 2026; they remain in Git history.

## Current technology

- Qt 6.8+ and Qt Quick
- QML presentation and keyboard-driven interface
- C++20 simulation core, independent of Qt
- CMake build system
- GitHub Actions for native and WebAssembly build validation

The standalone desktop application does not depend on Quickshell or Omarchy. Optional Omarchy integration may be considered later. The core is kept separate from presentation and platform code so another client can be evaluated without rewriting simulation rules.

## Implemented foundation

- A Qt application entry point loading an embedded QML module.
- A dark semantic-token theme baseline and reusable orbital viewport/telemetry shell.
- A Qt-facing simulation controller with explicit stowed, running, and paused states.
- A bounded fixed-step simulation clock, defaulting to 120 Hz.
- Earth-centred two-dimensional gravity and thrust integration using a velocity-Verlet step.
- Derived orbital diagnostics including specific energy, angular momentum, eccentricity, and periapsis.
- Configurable transfer-time pacing primitives, with a hard 120-second real-time ceiling.
- A headless orbital runtime connecting fixed-step scheduling to orbital integration.
- A core flight-command controller that converts caller-supplied thrust force and total mass into lateral acceleration using Newton's second law.
- A bounded propellant tank that validates capacity, consumption, and refill operations, plus tank-backed satellite mass accounting.
- A fuel-backed propulsion controller that consumes caller-supplied propellant mass flow over a caller-supplied frame duration and applies lateral acceleration to the orbital runtime. It does not invent thruster output or fuel-use values.
- A transfer burn-sequence executor that advances caller-authored manoeuvre segments one fixed simulation step at a time, recalculates mass from current tank contents, and supports cancellation and fuel-exhaustion aborts. A paced execution adapter connects those sequences to measured wall-clock time, retaining fractional step credit and exposing progress without calculating routes or waypoints.
- A fixed-step manual flight controller that integrates sustained A/D or H/L thrust through the existing propulsion and orbital path, consumes propellant at the prototype flow rate, and supports neutral coasting, pause, fuel exhaustion, and bounded catch-up. A clearly labelled prototype coast time scale of 120x keeps orbital motion visible and manual thrust meaningful during short sessions; it is an engineering placeholder, not final pacing or balance.
- Core orbital trajectory sampling and private transfer previews. A preview simulates a private copy of the current state, tank, and burn sequence to return the burn arc, resulting bound orbit, and predicted orbital elements without mutating the live flight.
- A prototype navigation slice with two inspectable lateral-arc burn plans, explicit propellant and time estimates, and keyboard-only selection, commit, and abort controls. Committing a plan drives the existing paced burn executor continuously; it never assigns a new orbital state. The values, arc labels, 120x coast scale, and preview geometry are engineering placeholders, not final balance, destinations, or route geometry.
- A dynamic Canvas orbital viewport with an Earth reference disc, current orbit, thickened selected transfer arc and predicted orbit, muted dotted alternative plan, flight trail, oriented satellite marker, thrust indicator, dashed capture envelope, small and large debris markers with large-object pass progress, cargo readout, legend, and keyboard hint. View range fits the current paths, debris, and satellite without QML owning physics.
- A flight computer message strip and expanded telemetry panel with propellant kg/bar, thrust and transfer status, cargo mass/bar and recovered material/component entries, debris contacts with pass state and nearest contact, predicted post-burn orbit, transfer progress, commit/abort controls, total satellite mass, orbital diagnostics, and live condition percentages plus core-classified warning/destroyed labels for the frame, installed components, and fixed PDU. All controls are keyboard-first and panel buttons do not take keyboard focus.
- A `CargoHold` core that stores raw materials and individual recovered component instances under a caller-supplied placeholder mass capacity in kilograms. Adds are atomic: a recovery chunk either fits completely or cargo stays unchanged.
- A deterministic `SalvageField` core with passive capture on circular capture-radius entry, release hysteresis before the same object can count another pass, fixed per-pass yields, persistent multi-pass progress for large debris, and whole-chunk cargo-fit checks. Large objects remain on orbit as hazards and do not break apart or drift during recovery.
- A deterministic prototype salvage engineering scenario built on the core: 400 km capture radius, 20 kg cargo limit, three passes for large debris, and nine objects yielding 65 kg total across Scrap Metal, Ordinary Metal, Electronics, Cables, Insulation, and all eight first-version slot component families. Its first simple panel-shard recovery and passive-capture hysteresis are preserved. All contents and values are provisional D-125 test placeholders.
- Controller and QML integration for passive salvage: debris contact snapshots and pass progress, a dashed capture envelope, debris markers, cargo mass and entries, flight-computer recovery messages, and a cargo-full message when the next chunk cannot fit. Cargo mass is added to satellite total mass and changes manual thrust acceleration and transfer-plan/preview mass; stowing or redeploying clears cargo.
- A component inventory that tracks individual component instances and aggregate mass, plus a validated component-state value model that keeps rarity, inherent quality, condition, and physical mass separate.
- A satellite assembly that transfers component instances between loose inventory and installed ownership, preserving component identity and aggregate mass.
- A satellite mass calculation that combines caller-supplied non-component dry mass, installed component mass, and propellant mass, feeding the Newton's-second-law thrust conversion. It defines no hull or fuel values.
- Read-only live orbital telemetry for eccentricity, periapsis, apoapsis, and orbital period, derived from the existing C++ orbital-elements core.
- Deterministic core tests and Qt application-layer tests, run through CTest.
- A CI job that builds the same Qt Quick application for single-threaded WebAssembly, runs a headless Chrome startup check, and runs a real-browser keyboard interaction check through Chrome DevTools. The interaction check sends live key events for deploy, thrust, pause, selection, commit, progress, abort, and stow, verifies visible state changes and pause stability with screenshots, and uploads the screenshots as CI diagnostics. After deploy, the initial deterministic debris capture is visible in the rendered cargo/salvage panels.

The preview deploys a deterministic 7,000 km circular Earth-orbit test scenario with a nine-object debris field and displays the satellite, orbit, debris contacts and capture envelope, cargo, orbital radius, speed, simulation time, step count, and the prototype transfer selection and commit controls. This is an engineering test scenario, not a confirmed campaign starting orbit or final salvage balance.

## Not implemented yet

The project has a first playable salvage and cargo flight slice, but it is not yet a complete salvage game. The core has fuel-backed lateral thrust, a prototype transfer flow, passive salvage capture, and placeholder cargo, and keyboard input drives transfer selection and flight, but final gameplay values and the following major systems remain outstanding:

- Application-level final propulsion configuration, thruster curves, fuel capacity, mass flow, force, and approved component-derived propulsion/performance relationships. Manual flight and the prototype navigation slice use clearly labelled placeholder values; they do not select final balance.
- Final salvage rules and values: capture geometry and probability, scoop equipment and performance, active hard-mode crab-claw scoop timing, cargo capacity, material/component yields, and multi-pass counts. The current 400 km capture radius, 20 kg cargo limit, 3-pass large-debris count, nine-object/65 kg field, and yields are replaceable engineering placeholders.
- Final transfer planning, destination selection, route/waypoint generation, and manual navigation UI. The prototype navigation slice supplies only two fixed arc burn plans; it does not solve routes, calculate final geometry, or implement manual waypoint plotting.
- Computer-generated route recommendations and manual waypoint plotting.
- Final fuel, mass, thrust consumption, damage, and repair rules integrated across the whole expedition.
- Final base power, upkeep, and failure rules, Achievements and Easter eggs content, and final balance numbers.
- Finished gameplay interface and interactive Chromebook/browser validation. The flight slice is implemented for both Linux and WebAssembly, but real-device browser interaction and sustained-input validation remain outstanding.

These systems must follow the confirmed decisions in [DESIGN.md](DESIGN.md). Unresolved gameplay details must not be invented merely to make a prototype appear complete.

## Controls

- Press `Space` to deploy the satellite, pause a running simulation, or resume a paused one.
- Hold `A` or `H` for left manual thrust, and `D` or `L` for right manual thrust. Manual thrust consumes propellant while applied and stops when steering returns to neutral or the tank is empty.
- Press `X` to stow and reset the current flight.
- Press `[` or `]` to select the previous or next prototype transfer plan.
- Press `Enter` to commit the selected prototype transfer after deploying the satellite.
- Press `Backspace` to abort the active transfer.
- Press `R` for an emergency repair of a damaged installed slot part (once per part per flight, from loose cargo stock). The fixed PDU and the frame cannot be repaired in flight.
- Press `M` while stowed to open the station menu. While docked, use Up/Down or W/S to move, Enter to activate, and Escape or Backspace to go back; `M` closes the menu at the main screen.
- Fly inside the station radius to dock automatically: cargo unloads into base storage, the campaign saves with one backup, and the station menu opens.
- Fly the satellite through a debris object's capture envelope to collect it automatically. Debris markers and the dashed green capture envelope are shown in the viewport; cargo mass and debris pass progress are shown in the telemetry panel. Large wrecks require three passes, each on a separate envelope entry, and pause if the next chunk will not fit.

Manual steering is locked while an automatic transfer burn is running. Passive salvage capture is paused during an active automatic transfer burn for this prototype, although the debris field keeps moving. Cargo is lost when the satellite is stowed or redeployed; docking at the base unloads it and saves the campaign. The prototype transfer plans, 400 km capture radius, 20 kg cargo limit, 3-pass large-debris count, nine-object/65 kg field, yields, component quality/condition, 120x coast time scale, station orbit, collision damage shares, construction recipes, starter stock, and base drain are engineering placeholders. They are not final destinations, route geometry, pacing, or balance, and manual waypoint plotting remains deferred.

## Build the native application

Install Qt 6.8 or newer, CMake, and a C++20 compiler. Ensure the Qt Quick Controls and Layouts QML modules are available at runtime.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/orbit-janitor
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for dependency boundaries, performance rules, and the WebAssembly delivery details.

## Browser direction

Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The browser build uses Qt for WebAssembly and reuses the existing Qt Quick interface and C++ application layer, including manual flight, the prototype transfer controls, and the salvage/cargo presentation; it is not a separate web implementation. The standalone Linux desktop remains the primary product.

CI packages the generated HTML, JavaScript, WebAssembly binary, Qt loader, and Qt splash asset as one artifact, then runs a headless Chrome startup check and a real-browser keyboard interaction check. The interaction check drives the served app with Chrome DevTools key events and verifies deploy, sustained motion, held manual thrust, pause stability, plan selection, commit, progress, abort, and stow through rendered screenshot changes; screenshots are retained as CI diagnostics and include the post-deploy salvage/cargo state. That automated check is not a substitute for interactive testing of rendering/input feel and simulation behaviour when the tab is backgrounded on a real Chromebook. See [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) for the manual Pages preview workflow. Public hosting is separate from CI and requires explicit approval.

## Contributing and design changes

Check [DESIGN.md](DESIGN.md) before changing gameplay rules. Keep core simulation code independent of Qt and keep QML out of authoritative physics. Do not publish a public browser build without explicit project-owner approval.
