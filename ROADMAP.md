# Orbit Janitor development roadmap

**Status:** Working delivery plan; estimates, not release commitments.  
**Last updated:** 29 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical game design:** [DESIGN.md](DESIGN.md)  
**Current project status:** [STATUS.md](STATUS.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

## Goal: first playable browser prototype

Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The first playable milestone is a small, end-to-end orbital salvage expedition that can be launched and played in a browser. It is not the complete campaign or the final simulation. The standalone Linux desktop remains the primary product and shares the same core.

The prototype should let a player:
1. Deploy and control a maintenance satellite in a continuous Earth-centred orbit.
2. Manoeuvre using working propulsion with fuel use represented.
3. Encounter and collect at least one class of orbital debris.
4. Carry salvage as cargo and recover useful material or components.
5. Return to and dock with the orbital base.
6. Repair, refuel, or otherwise prepare for another expedition using the implemented subset of station systems.
7. Complete a repeatable expedition loop with progress retained for the current play session; durable save/load can be added if it is required for the first browser hand-off.

The exact prototype content and balance will be deliberately narrow. This milestone is about proving that the core loop is enjoyable and technically reliable, not filling out every planned system.

## Pull-request plan

PR numbers after #11 are provisional sequencing targets. A milestone may be split if its scope or test surface becomes too large. PR #12 is the separate manual-only GitHub Pages workflow and is not a gameplay milestone. PRs #13–#18 are consolidated into `main`; #19–#21 remain.

| Planned PR | Milestone | Intended result | Exit criteria |
|---|---|---|---|
| #13 | Orbital world and debris | Model debris as independent orbital objects; deterministic world state; encounter/proximity queries; testable scenario setup. | Debris state advances consistently with the satellite and can be detected without relying on visual overlap. |
| #14 | Propellant storage and mass | Add bounded tank capacity, explicit consume/refill operations, and tank-backed satellite mass accounting without inventing fuel rates or tank component rules. | Valid/invalid tank states and mass accounting are covered by tests. |
| #15 | Fuel-backed propulsion | Connect caller-supplied thrust force, propellant mass flow, total mass, and frame duration to lateral steering and the orbital runtime. | Valid thrust changes the orbit and consumes the expected fuel; invalid inputs leave fuel and thrust unchanged; insufficient fuel does not consume propellant and clears runtime thrust. |
| #16 | Transfer execution foundation | Execute explicit caller-authored burn segments through fixed-step orbital simulation, fuel accounting, and changing satellite mass. | Burn sequences advance continuously, track progress, complete/cancel safely, and abort cleanly on fuel or integration failure. |
| #17 | Paced transfer execution | Connect caller-authored burn sequences to measured wall-clock pacing and expose deterministic progress/completion/cancellation. | A paced transfer executes every fixed step through the orbital runtime, preserves fractional step timing, and completes/cancels safely. |
| #18 | Prototype navigation | Add a small prototype navigation layer that supplies valid transfer burn sequences; keep final manual waypoint mapping deferred. | A selected transfer changes the orbit continuously, can be inspected/committed, and never teleports the satellite. |
| #19 | Salvage and cargo | Implement one debris collection path, cargo ownership, and a useful recovery result. | Player can encounter, collect, retain, and recover salvage with tests for invalid and capacity/ownership cases based on approved rules. |
| #20 | Base and expedition loop | Implement the minimum docking, station interaction, refuel/repair or replacement flow needed to turn salvage into another expedition. | Player can return, dock, resolve cargo, prepare, and launch again. |
| #21 | First playable browser prototype | Integrate the vertical slice, add session progress, improve onboarding and feedback, and validate the complete browser loop. | A new player can start, complete a salvage expedition, return to base, and begin another without developer intervention. |

**Planning estimate:** the plan from PR #13 through PR #21 is nine gameplay PRs after PR #11. PRs #13–#18 are consolidated into `main`; #19–#21 remain. PR #21 is the current target for the first playable browser prototype. This is a planning estimate, not a fixed commitment. It may change as the canonical design is translated into tested systems.

## Trajectory mapping: prototype versus later development

The first prototype needs continuous, physically simulated transfers, but it does **not** need the final precision of manual trajectory plotting.

For the prototype:
- Use a deliberately small, testable set of transfer options. The prototype navigation slice currently uses two fixed lateral-arc plans with placeholder values, not final destinations.
- Keep trajectory execution continuous through the existing orbital runtime.
- Make the chosen transfer understandable and observable to the player.
- Do not teleport between orbits or fake a transfer by assigning a new altitude.
- Keep the transfer solver and target representation explicit and replaceable. Do not present a provisional prototype mechanism as the final manual plotting system.

After the first playable prototype:
- Finalise the mapping from manual plotting cursor coordinates and waypoints to orbital states and manoeuvre constraints.
- Decide the final route geometry/curve and waypoint editing behaviour.
- Add the full manual plotting workflow described in DESIGN.md (P to plot, W/A/D cursor movement, Enter to place points, Enter twice to commit).
- Refine generated route recommendations, prediction confidence, feasibility handling, and CPU-dependent planning limits.
- Validate precision, edge cases, and fuel estimates against the final gameplay rules.

This separates the minimum transfer capability needed to prove the game loop from the more involved trajectory-authoring interface. The confirmed requirement that transfers are continuous remains in force in both phases.

## Later milestones beyond the first prototype

These are intentionally outside the #13–#21 estimate and may require another 3–5 or more PRs depending on scope:

- Final manual trajectory plotting and high-precision waypoint-to-orbit mapping.
- Computer-generated route recommendations and CPU-dependent prediction quality.
- Expanded debris classes, capture tools, salvage quality, and component variety.
- Component condition, wear, repair, power, and performance relationships.
- Orbital-base power generation, solar panels, upkeep, and failure/campaign consequences.
- Durable campaign persistence, progression, discoveries, and narrative delivery.
- More complete browser interaction, accessibility, performance, and device testing.
- Linux packaging, Arch/AUR distribution work, and optional Omarchy/Quickshell integration.

## Developer workflow and build tooling

A later engineering phase should review a convenient repository bootstrap/build workflow. The idea to discuss is a documented command sequence (potentially a small script) that obtains the repository, checks or installs prerequisites where appropriate, configures the build, compiles the project, and starts the application or browser preview.

The exact meaning and desired behaviour of the proposed curl-based setup should be confirmed before implementation. Any remote-install script must be inspectable, avoid silently running untrusted downloaded code, make dependencies and permissions clear, and support a safe manual path. This is developer tooling, not a prerequisite for the first gameplay systems.

## Engineering rules

- [DESIGN.md](DESIGN.md) is authoritative for confirmed gameplay decisions and unresolved design details.
- Do not turn an assistant proposal or a convenient implementation shortcut into an approved game rule.
- Keep authoritative physics and gameplay state in the C++ core; QML is presentation and input.
- Preserve the same application/core for Linux and WebAssembly unless evidence justifies a change.
- Add deterministic automated tests with each system and keep Linux and WebAssembly CI green.
- Prefer small vertical slices that can be played and evaluated over large collections of disconnected abstractions.
- Do not publish a public browser build without explicit approval.

## Current baseline

As of 29 December 2026:
- PRs #13–#17 and the manual-only Pages workflow from PR #12 are consolidated into `main` at `6338188`. The old stacked branches were removed after consolidation.
- The consolidated `main` passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native tests, WebAssembly packaging, DOM checks, and headless Chrome startup, in [run 52465524454](https://github.com/grepm/orbit/actions/runs/52465524454).
- PR #18 adds the prototype navigation slice: two inspectable fixed arc plans with explicit burn, pacing, and fuel details, plus keyboard-only selection, commit, progress, and abort controls. It passed Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly, including native/QML tests, WebAssembly packaging, DOM checks, and headless Chrome startup, in [run 52467415960](https://github.com/grepm/orbit/actions/runs/52467415960). Final route solving and manual waypoint plotting remain deferred.
- Browser gameplay is a desired delivery outcome for now because Arch Linux testing is unavailable. The manual-only Pages workflow has not been dispatched and public deployment still needs explicit approval.
- The current application is still a technical orbital preview, not a playable salvage loop.
