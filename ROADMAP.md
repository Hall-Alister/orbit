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
| **A — First playable flight** | Dynamic orbital viewport with visible satellite motion, sustained keyboard-only manual thrust, transfer previews, fuel and flight telemetry, flight-computer guidance, selection/commit/progress/cancel/stow, browser build. | A player can deploy, observe, control, and navigate a satellite through a complete, understandable flight session. | Implemented in the Milestone A flight slice; validation tracked below. |
| **B — Salvage and cargo** | Visible orbital debris, passive scoop collection, collection pass interaction, recovered components/materials, cargo tracking, multi-pass large debris, flight-computer guidance. | A player can encounter debris, recover something useful, and see it reflected in available resources. | Next, but blocked on owner decisions: scoop geometry/capture, cargo capacity/ownership, salvage contents/quantities, and multi-pass rules. |
| **C — Orbital base and docking** | Docking interaction, end flight session, keyboard-accessible station interface, owned satellites/condition, component inventory and satellite assembly, power/infrastructure foundation, expedition recovery. | A player can return to base, dock, inspect and manage the satellite, and prepare another expedition. | Planned; electrical/upkeep/failure rules require owner decisions. |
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
- Milestone B is blocked on owner decisions for scoop capture behaviour/geometry, cargo capacity/ownership, salvage contents/quantities, and multi-pass large-debris handling. Do not invent those rules.
- Browser gameplay remains a desired delivery outcome. The manual-only Pages workflow has not been dispatched, and public deployment still needs explicit approval.
