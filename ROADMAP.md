# Orbit Janitor development roadmap

**Status:** Working delivery plan; estimates, not release commitments.  
**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical game design:** [DESIGN.md](DESIGN.md)  
**Current project status:** [STATUS.md](STATUS.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## Goal: complete, playable orbital salvage and maintenance game

Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The standalone Linux desktop remains the primary product and shares the same core and application layer with the WebAssembly build. The project is developed as large vertical milestones that produce playable, integrated functionality rather than isolated abstractions.

## Active milestone plan

`DESIGN.md` is authoritative. Features that depend on unresolved decisions in `DESIGN.md` wait for the project owner's decision before implementation.

| Milestone | Scope | Exit criteria | Current status |
|---|---|---|---|
| **A — First playable flight** | Dynamic orbital viewport with visible satellite motion, sustained keyboard-only manual thrust, transfer previews, fuel and flight telemetry, flight-computer guidance, selection/commit/progress/cancel/stow, browser build. | A player can deploy, observe, control, and navigate a satellite through a complete, understandable flight session. | Implemented, validated, and merged into `main` through PR #19. |
| **B — Salvage and cargo** | Visible orbital debris, passive scoop collection, collection pass interaction, recovered components/materials, cargo tracking, multi-pass large debris, flight-computer guidance. | A player can encounter debris, recover something useful, and see it reflected in available resources. | Implemented and validated in PR #20 (open, not merged). Owner correction pending: debris must not travel with the satellite, and time progression feels too slow. |
| **C — Orbital base and docking** | Docking interaction, end flight session, keyboard-accessible station interface, owned satellites/condition, component inventory and satellite assembly, power/infrastructure foundation, expedition recovery. | A player can return to base, dock, inspect and manage the satellite, and prepare another expedition. | Partly unblocked: 29 December owner answers recorded in DESIGN.md for docking/save, cargo/storage, hangar/condition/construction, recovery, and menu. Base power, upkeep, and failure details remain open. |
| **D — Repeatable expedition and progression** | Preparation, deployment, navigation, salvage, fuel/component management, risk/recovery choices, docking, securing progress, reinvestment. | A repeatable campaign loop exists rather than isolated features. | Planned. |
| **E — Complete navigation system** | Generated route recommendations, alternative orbital paths, selection, manual trajectory plotting with P/A/D/W/Enter, waypoint editing, fuel reserve estimates, risk/salvage estimates, CPU prediction quality, continuous simulated transfers. | Both navigation methods are usable and integrated with the orbital simulation. | Planned; cursor-to-orbit mapping and route-generation rules require owner decisions. |
| **F — Campaign systems and world building** | Persistent base infrastructure, power/solar panels, component condition/maintenance, satellite ownership/recovery, discoveries and environmental storytelling, flight-computer dialogue, CPU scanning, destinations, narrative transmission progression, Titan endgame foundations. | Meaningful longer-term progression and a coherent narrative framework exist. | Planned; humanity's disappearance and exact Titan ending remain undecided. |
| **G — Polish, validation, distribution** | Keyboard-only audit, interface clarity, audio/feedback where appropriate, save/load reliability, performance/stability, Linux packaging/Arch/AUR preparation, browser reliability, real browser interaction testing, regression coverage, player documentation. | Stable, usable game with documented limitations; browser deployment remains manual and approval-gated. | Planned. |

## Milestone A — implemented flight slice

The implemented slice turns the previous technical preview into a complete flight session:

- The controller advances ordinary flight with a fixed-step manual-flight accumulator using a **provisional 30x coast time scale** (an engineering placeholder for session visibility, not final pacing).
- Holding A/D or H/L applies sustained prototype lateral thrust through the existing propulsion controller, consuming propellant and changing the orbit continuously. Releasing steering coasts; empty propellant disables manual thrust.
- Space deploys, pauses, and resumes. X stows and resets. Manual steering is locked during active automatic transfers.
- The viewport uses Canvas with dynamic zoom to fit the satellite, current orbit, trail, and previews. It draws a stylized Earth, solid teal current orbit, thick amber selected transfer arc and predicted orbit, muted dotted alternative plan, green flight trail, oriented satellite, and thrust marker. A legend and keyboard hint explain the view.
- Transfer previews simulate private copies of state, tank, and burn sequence; they never change the live flight. The controller throttles preview refresh during coasting and refreshes immediately on selection, commit, abort, and completion.
- The telemetry panel shows flight-computer messages, mission/thrust state, propellant in kilograms with a gauge, selected plan details, predicted post-burn orbit, transfer state and progress, commit/abort controls, and orbital diagnostics.
- The keyboard handler covers all controls, and panel buttons use `Qt.NoFocus` so they do not steal flight input.

Prototype engineering placeholders in this slice remain replaceable: 20 kg tank capacity, 10 kg initial propellant, 100 N thrust, 0.02 kg/s flow, 100 kg non-propellant mass, 24,000 steps per transfer, two lateral-arc plans, and the 30x coast time scale. They are not final balance, destinations, route geometry, or pacing decisions.

## Milestone B — implemented salvage and cargo slice

Milestone B builds on Milestone A (now merged into `main`) and uses the owner's approved prototype rules. Every value below is a clearly labelled engineering placeholder, not final capture geometry, cargo balance, yields, or repair/construction economy:

- **Scoop capture:** deterministic circular capture radius around the satellite with automatic passive capture on entry, no random roll. Prototype radius: **400 km**. Objects can count another pass only after leaving a release radius of **1.10x** the capture radius, so remaining inside the envelope does not repeat collection.
- **Cargo capacity:** placeholder mass limit of **20 kg**. Cargo mass counts toward satellite total mass, changing manual thrust acceleration and transfer-plan/preview mass.
- **Cargo ownership/loss:** cargo belongs to the active satellite and is unsecured until future docking support. Stowing or redeploying loses that expedition's cargo; wreck recovery is later work.
- **Salvage yields:** fixed placeholder yields per debris class. The deterministic four-object field has two small objects (Solar Panel Shard, Avionics Module) and two large wrecks (Solar Truss Wreck, Battery Cask Wreck). Yields include Scrap Metal, Electronics, and CPU, Solar Panel, and Battery component instances from confirmed families. Total yield is 24.5 kg, exceeding the 20 kg cargo limit, so the player must choose recoveries.
- **Large debris:** fixed **3-pass** placeholder recovery count with persistent progress across passes. Each envelope entry adds one recovery increment; the object remains on orbit as a hazard and does not break apart or drift. The next pass chunk must fit cargo completely; otherwise progress and cargo stay unchanged and the flight computer reports a cargo limit.
- **Prototype debris field:** small deterministic field on known orbits, labelled as an engineering test scenario. Debris moves under the existing two-body debris model.
- **Prototype capture timing limit:** passive capture is processed during ordinary/manual flight only. During an active automatic transfer burn, cargo and burn sequence stay fixed and the debris field still moves; capture resumes once normal flight resumes.
- **Presentation:** viewport shows small debris diamonds, large debris squares with pass-progress arcs and in-envelope rings, a dashed capture envelope, cargo readout, and legend rows. Telemetry adds cargo mass/bar, remaining capacity, unsecured warning, material and component entries, debris contact distances/detail/in-envelope state, nearest contact, and total mass. Flight-computer messages report recovery, multi-pass progress, and cargo-full states.
- **Core and tests:** Qt-independent `CargoHold`, `SalvageField`, and `PrototypeSalvage` implement the rules; core tests cover atomic cargo adds, capture hysteresis, transactional multi-pass progress, cargo-full handling, and deterministic advance. Controller tests cover initial capture, cargo presentation, debris motion, cargo reset on stow, and cargo mass reducing manual thrust acceleration.

## Milestone C owner decisions (recorded 29 December 2026)

The owner answered the six Milestone C groups on 29 December 2026. Full rules and decision-register entries are in `DESIGN.md` (D-071 to D-089).

1. **Docking and saving — answered direction:** Arrival at the base automatically docks and saves. Save slots overwrite; the previous save becomes one backup snapshot. New Expedition sends the satellite/player out again on another pass without wiping the campaign. New Run is a factory reset: it erases storyline progress, recovered-component progress, all satellites, and all other campaign progress. The starting state after New Run is one basic satellite in the hangar. Open: exact arrival radius, save-slot count, snapshot scope, save format, and the basic satellite's components.
2. **Cargo and storage — answered direction:** Cargo unloads automatically on arrival into unlimited base storage. Stored goods are used for repair and preparation, and a certain amount of stored goods is needed to prepare. Base storage is accessible inside a decided station radius; outside, only the satellite's limited onboard storage is available. Open: radius, transfer interface, and exact quantities.
3. **Base power, upkeep, and failure — still open:** The owner supplied component/system families (computing, power, propulsion, salvage, structure, connections; DESIGN.md section 8.1.1), but did not resolve base power storage, base consumers, degradation, time while away or closed, warning/failure thresholds, emergency recovery, or base repair/expansion. This blocks only the base-upkeep parts of Milestone C.
4. **Hangar, satellites, condition, and construction — answered direction:** Hangar capacity is unlimited. Launch uses a simple pop-up window. Condition loss comes from impacts, with much smaller degradation as time passes. Construction uses fixed recipes that depend on inventory; repairs can consume smaller amounts for smaller condition increases. Answered in the first Stage 1 batch (DESIGN.md D-090 to D-095): fixed frame recipe with chosen compatible parts and material variants (material affects durability), typed slots, cables/insulation dual role with metal sheeting consumable-only, separate optional flight controller, first-version scope of core flight plus power dependency, and one basic satellite in the hangar after New Run. The second Stage 1 batch (D-096 to D-101) confirmed: each frame recipe defines its own typed slots; one frame recipe with a material sub-choice; installed instances plus loose consumable stock for cables and insulation; minimal role-based component statistics; station repairs plus limited emergency in-flight repair; a fixed preparation kit consumed on launch. The third Stage 1 batch (D-102 to D-107) confirmed: first-version components are the core flight and power set (frame, CPU, thruster, fuel bank, solar panel, battery, PDU, installed cables, installed insulation, collection scoop); New Run starts with a ready-to-fly basic satellite using lowest-quality parts; the first version has one starter frame with eight typed slots; emergency in-flight repair is one per component per flight with a small gain and onboard stock only; the preparation kit depends on the launched satellite; each repair material has a clear repair use. The fourth Stage 1 batch (D-108 to D-113) confirmed: the PDU is a fixed fitting of the starter frame (eight slots kept); the preparation kit is a base kit plus a charge per filled slot; the player chooses small or large repairs; provisional realistic placeholder statistics that are not final; three provisional quality levels and three provisional rarity levels; two starter-frame material variants (standard metal and scrap mix). Open: exact recipes and amounts, final statistics, exact durability difference between frame variants, exact repair amounts, whether cables/insulation take in-flight repair, and base power/upkeep.
5. **Lost satellites and recovery — answered direction:** Recovery can be partial or full. Longer delay causes parts to drift farther apart and degrade. CPU and RAM suffer in freezing cold but remain recoverable if the main enclosure is intact. Recovery uses normal salvage passes like other space junk. Lost-satellite debris can hit the base. CPU recovery information is low = last seen, medium = search grid, high = likely locations from factors, last thrust, and last position; drift applies. Open: extra failure conditions, exact rates, parts lost, base-collision damage, and CPU thresholds/search-grid values.
6. **Station menu and milestone scope — answered direction:** The station menu is a normal menu. The top bar has Settings and Save/Quit/New Run buttons; a menu button can group save/quit/runs. A hangar bar accesses other satellites; a construction shop handles building and repair; launch uses a pop-up window. Open: exact hierarchy, placement of Achievements and Easter eggs, and which items are placeholders or deferred.

### Confirmed corrections from browser preview

- Debris must be stationary or in a slower orbit. The satellite passes once and must come around again. The current prototype's debris field can travel with the satellite; treat that as a prototype defect to fix.
- Time progression in the current prototype feels too slow; faster time acceleration is desired.

### Stage 1 design interview

The first Stage 1 question batch was answered on 29 December 2026 and recorded in `DESIGN.md` (D-090 to D-095): framed recipe with chosen parts and material variants whose material affects durability; typed slots; dual role for cables and insulation with metal sheeting consumable-only; flight controller as a separate optional upgrade; first-version scope of core flight plus power dependency; one basic satellite in the hangar after New Run. The owner clarified that "several yk" meant several crafting recipes, not a unit.

The second Stage 1 question batch was answered on 29 December 2026 and recorded in `DESIGN.md` (D-096 to D-101): each frame recipe defines its own typed slots; the construction shop presents one frame recipe with a material sub-choice; cables and insulation exist as installed instances plus loose consumable stock; first-version components use minimal role-based statistics (mass, condition, quality, one main role statistic, power draw where relevant); repairs are performed at the station with a limited emergency in-flight repair; launching consumes a fixed preparation kit of stored goods shown in the launch pop-up. The third Stage 1 question batch was answered on 29 December 2026 and recorded in `DESIGN.md` (D-102 to D-107): first-version components are the core flight and power set; New Run starts with a ready-to-fly basic satellite built from lowest-quality parts; one starter frame with eight typed slots (1 propulsion, 1 fuel, 1 computing, 2 power, 1 utility, 1 connection, 1 protection); emergency in-flight repair limited to one repair per component per flight with a small gain and onboard stock only; satellite-dependent preparation kit; clear repair use per material. The chosen eight-slot layout has no dedicated PDU slot, so PDU mounting is recorded as open. The fourth Stage 1 question batch was answered on 29 December 2026 and recorded in `DESIGN.md` (D-108 to D-113): PDU as a fixed fitting of the starter frame with eight slots kept; preparation kit as a base kit plus a charge per filled slot; player chooses small or large repairs; provisional realistic placeholder statistics marked as not final; three provisional quality levels and three provisional rarity levels; two starter-frame material variants (standard metal and scrap mix). The next batch covers remaining construction details (recipe amounts, frame-variant durability, repair amounts, dismantling, repair time/power) and Milestone C open items (base power/upkeep, save slots, storage and docking radius). Herdr was unavailable in this workspace, so the multi-agent debate workflow could not run for these documentation passes.

## Historical PR baseline (through PR #18)

The earlier stacked-PR plan (#13–#21) is superseded by the Milestone A–G plan above. Its completed foundations remain in `main`:

- PR #18 added the prototype navigation slice with two fixed arc plans and selection/commit/abort controls; it passed Linux and WebAssembly CI in [run 52467415960](https://github.com/grepm/orbit/actions/runs/52467415960).
- Earlier PRs delivered the fixed-step orbital core, diagnostics, debris world, propellant tank and mass accounting, fuel-backed propulsion, explicit transfer burn execution, paced execution, component inventory/assembly, and browser packaging. The consolidated baseline passed CI in [run 52465524454](https://github.com/grepm/orbit/actions/runs/52465524454).
- Final route solving, manual waypoint plotting, base power, cargo, and campaign persistence were not part of that baseline.

## Trajectory mapping: prototype versus later development

The current prototype uses two fixed lateral-arc plans with placeholder values, not final destinations. It keeps trajectory execution continuous through the orbital runtime and never teleports the satellite. The solver and target representation remain explicit and replaceable. Milestone E will settle manual waypoint-to-orbital-state mapping, route geometry/editing, generated recommendations, prediction confidence, and CPU-dependent planning limits. The confirmed requirement that transfers are continuously simulated remains in force.

## Engineering rules

- [DESIGN.md](DESIGN.md) is authoritative for confirmed gameplay decisions and unresolved design details.
- Do not turn an assistant proposal or convenient shortcut into an approved game rule. Stop and ask when a dependent decision is unresolved; batch related questions into one check-in.
- Temporary placeholders are allowed only when genuinely needed for a prototype and must be labelled, isolated, documented, and replaceable.
- Keep authoritative physics and gameplay state in the C++ core; QML is presentation and input.
- Preserve the same application/core for Linux and WebAssembly unless evidence justifies a change.
- Add deterministic automated tests for new core functionality and keep Linux and WebAssembly CI passing.
- Verify CI against the actual latest commit. A startup smoke test is not proof of full interactive browser gameplay.
- Do not merge pull requests without explicit approval. Do not deploy or publish without explicit approval.
- Keep changes in coherent, reviewable batches and keep this roadmap accurate.

## Current baseline

As of 29 December 2026:

- `origin/main` is at `a56f1a4`: PR #19 is merged into `main`, and repository agent instructions (`AGENTS.md`, including the Herdr debate workflow) were added. The pre-merge consolidated baseline passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly.
- PR #19 (Milestone A flight slice) is merged. It passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native/QML tests, packaging, DOM checks, headless Chrome startup, and a real-browser keyboard interaction smoke check with screenshot review: [PR #19](https://github.com/grepm/orbit/pull/19).
- Milestone B (salvage and cargo) is implemented in [PR #20](https://github.com/grepm/orbit/pull/20) on `feature/milestone-b-salvage`. The validated Milestone B commits `345b6d5` and `ee7a409` passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly; code commit `1230ff9` passed in [run 52476392359](https://github.com/grepm/orbit/actions/runs/52476392359), and `345b6d5` passed in push [run 52477115027](https://github.com/grepm/orbit/actions/runs/52477115027) and pull-request [run 52477120457](https://github.com/grepm/orbit/actions/runs/52477120457). PR #20 remains open and unmerged. The branch now merges `origin/main` and records the 29 December owner decisions; re-run CI on the new head.
- Browser gameplay remains a desired delivery outcome. The manual-only Pages workflow has not been dispatched, and public deployment still needs explicit approval.
