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
| **A — First playable flight** | Dynamic orbital viewport with visible satellite motion, sustained keyboard-only manual thrust, transfer previews, fuel and flight telemetry, flight-computer guidance, selection/commit/progress/cancel/stow, browser build. | A player can deploy, observe, control, and navigate a satellite through a complete, understandable flight session. | Implemented and validated in PR #19 (open, not merged). |
| **B — Salvage and cargo** | Visible orbital debris, passive scoop collection, collection pass interaction, recovered components/materials, cargo tracking, multi-pass large debris, flight-computer guidance. | A player can encounter debris, recover something useful, and see it reflected in available resources. | Implemented and validated in PR #20 (open, not merged). |
| **C — Orbital base and docking** | Docking interaction, end flight session, keyboard-accessible station interface, owned satellites/condition, component inventory and satellite assembly, power/infrastructure foundation, expedition recovery. | A player can return to base, dock, inspect and manage the satellite, and prepare another expedition. | Planned; docking, cargo, base upkeep, failure, recovery, and save rules require owner decisions. |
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

Milestone B is stacked on the Milestone A branch and uses the owner's approved prototype rules. Every value below is a clearly labelled engineering placeholder, not final capture geometry, cargo balance, yields, or repair/construction economy:

- **Scoop capture:** deterministic circular capture radius around the satellite with automatic passive capture on entry, no random roll. Prototype radius: **400 km**. Objects can count another pass only after leaving a release radius of **1.10x** the capture radius, so remaining inside the envelope does not repeat collection.
- **Cargo capacity:** placeholder mass limit of **20 kg**. Cargo mass counts toward satellite total mass, changing manual thrust acceleration and transfer-plan/preview mass.
- **Cargo ownership/loss:** cargo belongs to the active satellite and is unsecured until future docking support. Stowing or redeploying loses that expedition's cargo; wreck recovery is later work.
- **Salvage yields:** fixed placeholder yields per debris class. The deterministic four-object field has two small objects (Solar Panel Shard, Avionics Module) and two large wrecks (Solar Truss Wreck, Battery Cask Wreck). Yields include Scrap Metal, Electronics, and CPU, Solar Panel, and Battery component instances from confirmed families. Total yield is 24.5 kg, exceeding the 20 kg cargo limit, so the player must choose recoveries.
- **Large debris:** fixed **3-pass** placeholder recovery count with persistent progress across passes. Each envelope entry adds one recovery increment; the object remains on orbit as a hazard and does not break apart or drift. The next pass chunk must fit cargo completely; otherwise progress and cargo stay unchanged and the flight computer reports a cargo limit.
- **Prototype debris field:** small deterministic field on known orbits, labelled as an engineering test scenario. Debris moves under the existing two-body debris model.
- **Prototype capture timing limit:** passive capture is processed during ordinary/manual flight only. During an active automatic transfer burn, cargo and burn sequence stay fixed and the debris field still moves; capture resumes once normal flight resumes.
- **Presentation:** viewport shows small debris diamonds, large debris squares with pass-progress arcs and in-envelope rings, a dashed capture envelope, cargo readout, and legend rows. Telemetry adds cargo mass/bar, remaining capacity, unsecured warning, material and component entries, debris contact distances/detail/in-envelope state, nearest contact, and total mass. Flight-computer messages report recovery, multi-pass progress, and cargo-full states.
- **Core and tests:** Qt-independent `CargoHold`, `SalvageField`, and `PrototypeSalvage` implement the rules; core tests cover atomic cargo adds, capture hysteresis, transactional multi-pass progress, cargo-full handling, and deterministic advance. Controller tests cover initial capture, cargo presentation, debris motion, cargo reset on stow, and cargo mass reducing manual thrust acceleration.

## Owner decisions needed before Milestone C

`DESIGN.md` confirms that the station is a menu hub, docking ends flight and opens the station menu, the base is an abandoned maintenance station and datacentre that needs maintained power including solar panels, and losing a satellite is separate from campaign failure. These details are still unresolved and block Milestone C implementation:

1. **Docking and saving:** What triggers docking: automatic arrival inside a base radius, or a key press near the base? Which flight states and cargo states allow docking? Does docking save automatically, or must the player select Save? What save format, slot count, and campaign reset rules apply? What is the difference between "New run" and "New expedition"?
2. **Cargo securing and base storage:** On docking, is all cargo secured and unloaded automatically, or does the player choose what to unload? Does unsecured cargo stay on the satellite? Is base storage unlimited? How are stored materials and components used for repair, construction, and preparation?
3. **Base power, upkeep, and failure:** Which base systems and power consumers exist beyond solar panels? Does the base store power in batteries? How are power generation, consumption, and warnings shown? How quickly does the base degrade? Does time advance while the player is away or while the game is closed? What thresholds cause warnings or campaign failure? Is there an emergency recovery period? Can the player repair or expand the base?
4. **Hangar, satellites, condition, and construction:** How many satellites can the player own, and how does the player choose, launch, and prepare one? What are the starting loadout, component slots, and compatibility rules? What causes component condition loss, and what are the repair costs and field-repair limits? Are construction rules recipe-based or flexible? Which component performance rules (thrust, fuel use, power, CPU estimates, scoop behaviour) are required in Milestone C, and which can stay mass-only placeholders?
5. **Lost satellites and recovery:** Which failure conditions exist beyond fuel exhaustion and all components below 10%? How long can a lost satellite be recovered? What determines which materials, components, and cargo are lost? Does recovery return the whole satellite or only remaining parts? Can a lost satellite collide with debris or the base? How accurate are poor and capable CPU recovery estimates? What search area, drift model, and recovery interface apply?
6. **Station menu and milestone scope:** What is the menu hierarchy, and where do the confirmed options (Hangar, Achievements, Easter eggs, Quit, Save, New run) and management actions (repair, construction, satellite selection, preparation) live? Which menu items are functional in Milestone C, which are labelled placeholders, and which are deferred? Can the player undock and launch directly from the menu?

If the owner approves clearly labelled, isolated prototype rules for any item, that can unblock the relevant part of Milestone C.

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

- `main` is at `0af1698` (PR #18 merge) and passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly with native/QML tests, packaging, DOM checks, and headless Chrome startup.
- PR #19 on branch `feature/milestone-a-flight` adds Milestone A manual flight, trajectory previews, dynamic Canvas viewport, flight-computer/telemetry interface, updated keyboard controls, tests, and documentation. It passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native/QML tests, packaging, DOM checks, headless Chrome startup, and a real-browser keyboard interaction smoke check with screenshot review: [PR #19](https://github.com/grepm/orbit/pull/19).
- Milestone B (salvage and cargo) is implemented on stacked branch `feature/milestone-b-salvage` (base: `feature/milestone-a-flight`) in [PR #20](https://github.com/grepm/orbit/pull/20) using the owner-approved prototype rules above. Final commit `345b6d5` passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly in push [run 52477115027](https://github.com/grepm/orbit/actions/runs/52477115027) and pull-request [run 52477120457](https://github.com/grepm/orbit/actions/runs/52477120457), including native/QML tests, WebAssembly packaging, DOM checks, headless Chrome startup, the real-browser keyboard interaction check, and artifact upload. Code commit `1230ff9` passed the same checks in [run 52476392359](https://github.com/grepm/orbit/actions/runs/52476392359); reviewed screenshots from that run show salvage capture, cargo, debris contacts, capture envelope, and cargo reset on stow. PR #20 is open and not merged. Recommended merge order: merge PR #19 first, then retarget PR #20 to `main`.
- Browser gameplay remains a desired delivery outcome. The manual-only Pages workflow has not been dispatched, and public deployment still needs explicit approval.
