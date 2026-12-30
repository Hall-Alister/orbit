# Orbit Janitor — development handoff

**Last updated:** 30 December 2026
**Repository:** https://github.com/grepm/orbit
**Main baseline:** `main` at `1ab4245` (PR #30; Dependabot #22–#25 and the Pages hidden-file fix merged)
**Current integration:** `feature/repeatable-prototype-loop`; Task 4 code commit `4bc4b48` and subsequent pushed documentation follow-ups. Read `git log` for the latest branch head; Task 1 `3edf48c`, Task 2 `3417a33`, Task 3 integration/docs commit `60940bd`, merge `0c4bf20`.
**Audience:** any coding agent (Freebuff CLI, Codex, or a subagent) working on the repository, and the project owner moving development from the web client to a CLI on an Ubuntu VM.

This file records decisions, conventions, tooling facts, and validation recipes that were agreed in the 29–30 December 2026 work chat but were never written into the repository, together with the exact current state of the code. Read it before you write code. `DESIGN.md` remains the authoritative gameplay specification; if this file and `DESIGN.md` disagree on gameplay, `DESIGN.md` wins and this file must be corrected.

**How to use this file**

1. Read the reading order in section 1.
2. Read the guardrails in section 2. They are mandatory.
3. Check the current state in section 3 and the owner working agreements in section 4.
4. Before any build, test, git, or CI action, read sections 7 and 8. They contain exact commands for the Ubuntu VM and the sandbox, and the GitHub access method.
5. Before coding, read sections 9 to 12 for design rules, implementation state, and conventions.
6. Check sections 13 to 17 for pending work, known limits, open questions, and next steps.

---

## 1. Reading order and authority

Read these in order before the first code change:

1. `docs/HANDOFF.md` (this file) — working agreements, tooling, exact commands, current state.
2. `DESIGN.md` — authoritative gameplay specification and decision register (D-001 onward; latest are D-129 to D-132). Preserve its decision labels: **CONFIRMED**, **CONFIRMED DIRECTION / DETAILS OPEN**, **DETAILS OPEN**, **PROPOSED ONLY / DETAILS OPEN**, **UNRESOLVED / PROPOSED ONLY**, **UNRESOLVED**, **REJECTED / NOT THE INTENDED DESIGN**.
3. `AGENTS.md` — repository-wide rules for agents.
4. `README.md` — overview, controls, build commands, current limitations.
5. `STATUS.md` — plain-language project dashboard.
6. `ROADMAP.md` — milestone plan, exit criteria, provisional values.
7. `docs/ARCHITECTURE.md` — module boundaries, classes, save layer, tests.
8. `docs/DEVELOPMENT_STATUS.md` — implementation status and validation history.
9. `docs/REPOSITORY_HEALTH.md` — 30 December 2026 repository review, settings applied, gaps found.
10. `docs/BROWSER_PREVIEW.md` — manual-only GitHub Pages workflow.
11. Older engineering notes: `docs/ORBITAL_SIMULATION.md`, `docs/ORBITAL_ELEMENTS.md`, `docs/TRANSFER_PACING.md`.

Authority order when documents disagree: the code and GitHub state must be checked; `DESIGN.md` is authoritative for gameplay decisions; direct project-owner decisions win over assistant proposals, old summaries, and convenience choices. Use the current branch table in section 3 and verify changes against `git log`, the code, and the applicable CI result; unpushed commits have no CI result.

---

## 2. Active Context & Guardrails (summary)

This is the concise guardrail list that also appears in `AGENTS.md`.

- **Project:** Orbit Janitor, a retro-styled 2D top-down orbital salvage and maintenance game (Qt 6.8+ / Qt Quick / QML / C++20 / CMake). The player runs a maintenance satellite in Earth orbit, collects debris, recovers components, maintains the satellite, returns to a persistent orbital base, and moves toward contact with a surviving colony on Titan. The flight computer is a dry, irritated, technically capable character; not a cheerful assistant.
- **Platforms:** standalone Linux desktop is the primary product; Arch Linux/AUR is the intended distribution target; Omarchy/Quickshell must stay optional. Browser gameplay (same Qt Quick/C++ app compiled to single-threaded WebAssembly) is a desired delivery outcome for now because the owner has no Arch Linux for testing; it is not a separate JavaScript game.
- **Architecture:** C++ core (`src/core/`) owns authoritative simulation and gameplay and stays Qt-free and file-I/O-free. Qt adapter (`src/app/SimulationController`) wires core to QML. QML (`qml/`) is presentation and keyboard input only; it must not own physics or duplicate game rules. Core rules live once, in the core.
- **Design uncertainty:** `DESIGN.md` is authoritative. If a required rule, value, or behaviour is unresolved, stop before implementing the dependent part, state the exact ambiguity, give the smallest set of alternatives, and ask the owner. Batch related questions into one check-in. Continue independent work. Temporary placeholders are allowed only when needed, must be labelled provisional/not final (D-125), isolated, documented, and easy to replace. Never turn an implementation convenience into a permanent game rule.
- **Placeholders:** every numeric gameplay value in the current build is provisional (see `DESIGN.md` D-125 and the README placeholder lists). Do not present them as final balance.
- **Validation:** never continue past a failed local test, build, or GitHub Actions check. Stop, tell the owner which check failed with the exact error, fix the cause, and re-run that check. Check CI on every pushed head; a green run on an older commit does not cover a new head. Report only what was actually verified; say what was not verified. A headless Chrome startup test is not proof of playable browser interaction; real Chromebook/device testing has not been done.
- **Git and GitHub:** commit only when asked (the standing pattern in this project is: owner asks for work, agent commits on a feature branch, opens a PR to `main`, checks CI on the head, merges when green if authorised). Never force-push, never delete branches, never discard existing work. Merge via `gh pr merge --merge --delete-branch=false`. Do not change repository settings, deploy, merge, or publish without explicit owner approval for that action. The manual Pages workflow must stay manual and approval-gated.
- **Ownership boundaries:** do not silently change the premise, tone, controls, tech stack, platform priorities, or confirmed mechanics. Propose major architecture changes with evidence and get approval.
- **Secrets:** the GitHub token lives only in the project secret `grepm_orbit_freebuff` and environment variables; never put it in a file, a commit, a command, or chat. Never commit `.env`, logs, `tools/`, or build directories.

---

## 3. Current baseline and local integration (30 December 2026)

### 3.1 Git and remote state

| Item | State |
|---|---|
| `main` | `1ab4245` — PR #30, including PR #21, PRs #26–#28, Dependabot #22–#25, and the Pages hidden-file fix |
| Task 1 branch | `feature/component-condition-panel` at `3edf48c` — condition telemetry |
| Task 2 branch | `feature/repeatable-prototype-loop` at `3417a33` before integration |
| Current branch | `feature/repeatable-prototype-loop`, pushed; latest head is in `git log` |
| GitHub writes / CI | Task 4 code and documentation commits were pushed successfully. Check “Build and test” for the latest head before reporting CI; no green result is assumed from an earlier commit. Historical CI results apply only to their recorded pushed heads. |
| GitHub Pages | No deployment performed; the workflow stays manual and approval-gated. |

Do not claim a green Actions result for the current local branch. Do not push from this workspace.

### 3.2 Task 1 — component condition telemetry

- `SimulationController` exposes a read-only ordered list for the frame, installed typed-slot components, and fixed PDU with condition percentage and core-owned warning/destroyed classification.
- `TelemetryPanel.qml` presents the data in a titled, keyboard-independent section. D-130 thresholds remain core-owned; no new threshold was added.
- Core classification, controller update/order/repair, and QML presentation tests cover the feature.
- D-129's provisional 75/25 collision split means frame failure precedes installed-part warnings in ordinary collisions. Installed-part warnings remain rare in play unless the owner changes the damage model; test hooks can set conditions directly.

### 3.3 Task 2 — repeatable prototype expedition

- `PrototypeSalvage` now contains nine deterministic crossing-orbit objects with a 65 kg total scenario yield. All eight first-version slot families are recoverable, plus materials for the provisional preparation kit and spare-PDU recipe. Every individual yield fits the 20 kg cargo limit, so the scenario requires multiple loads. This is D-125 engineering placeholder content, not final salvage rules or balance; onboarding objects, capture hysteresis, and the three-pass large-wreck behavior remain.
- Controller coverage proves launch, salvage, docking/unload, station reinvestment/repair, satellite loss, replacement construction/launch, and save/load. Deterministic test hooks avoid long wall-clock waits.

### 3.4 Combined local validation

- Native configure/build: `cmake -S . -B /tmp/orbit_task3_native -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/tmp/Qt/6.8.3/gcc_64 -DBUILD_TESTING=ON && cmake --build /tmp/orbit_task3_native --parallel 4` — passed.
- Full CTest: `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ctest --test-dir /tmp/orbit_task3_native --output-on-failure` — 26/26 passed, including `orbit_app_tests` and `orbit_qml_tests`.
- Startup smoke: `set +e; timeout 5s env QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software /tmp/orbit_task3_native/orbit-janitor > /tmp/orbit_task3_smoke.log 2>&1; smoke_code=$?; cat /tmp/orbit_task3_smoke.log; printf 'smoke_exit=%s\n' "$smoke_code"; test "$smoke_code" -eq 124; ! rg -i 'qml.*(warning|error)|warning.*qml|error.*qml' /tmp/orbit_task3_smoke.log` — expected exit 124 and no QML warnings.
- WebAssembly configure/build: `source /tmp/emsdk/emsdk_env.sh >/dev/null && /tmp/QtWasm/6.8.3/wasm_singlethread/bin/qt-cmake -S . -B /tmp/orbit_task3_wasm -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBUILD_TESTING=OFF -DQT_HOST_PATH=/tmp/Qt/6.8.3/gcc_64 && cmake --build /tmp/orbit_task3_wasm --parallel 2` — passed. `for f in orbit-janitor.html orbit-janitor.js orbit-janitor.wasm qtloader.js qtlogo.svg; do test -s "/tmp/orbit_task3_wasm/$f" || exit 1; done` — all five present/non-empty.
- Python: `python3 -m unittest discover -s scripts -p 'test_*.py'` — 5/5 passed.
- No visual UI inspection, local headless Chrome interaction test, or real Chromebook/device test was performed. Full command lines and file checks are in the Task 3 report/commit context; do not infer browser playability from the build alone.

### 3.5 Main baseline capabilities

`main` at `1ab4245` contains the fixed-step orbital simulation, prototype navigation, original salvage field, station/campaign systems, save layer, D-129 to D-132 collision/condition/loss rules, and earlier CI-validated work. The two local branches above add the component condition panel and repeatable prototype expedition content/controller coverage. See `git log --graph --decorate` for exact local history.

### 3.6 Task 4 — lost-satellite visibility and recovery attribution

- `BaseCampaign::lostSatelliteSummaries()` returns summaries derived only from stored loss records and campaign time: name, frame variant, age, last-known position/radius, and count of present slot/PDU components.
- `SimulationController::lostSatelliteEntries` publishes the summaries. The station menu shows recorded orbit/age and the ordinary salvage-pass hint; deployment reports tracked lost debris; salvage messages distinguish lost-satellite parts/materials.
- Controller debris IDs are mapped to their original record IDs. Completed events remove only their own debris IDs, partial progress leaves those IDs intact, and a record is removed only when no generated objects for that record remain. Existing D-125 degradation/drift remains unchanged.
- New deterministic tests cover summary data, station visibility, launch feedback, partial and per-record completion, and save/load. A test-only exact-ID capture hook narrows the capture envelope so the deterministic test can isolate one piece when production capture radii would collect neighboring test objects together.

### 3.7 Task 4 local verification

- Native configure/build: `cmake -S . -B /tmp/orbit_task4_native -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/tmp/Qt/6.8.3/gcc_64 -DBUILD_TESTING=ON && cmake --build /tmp/orbit_task4_native --parallel 4` — passed.
- Full tests: `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ctest --test-dir /tmp/orbit_task4_native --output-on-failure` — 26/26 passed, including `orbit_app_tests` and `orbit_qml_tests`.
- Startup smoke: `set +e; timeout 5s env QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software /tmp/orbit_task4_native/orbit-janitor > /tmp/orbit_task4_startup.log 2>&1; smoke_code=$?; cat /tmp/orbit_task4_startup.log; printf 'smoke_exit=%s\n' "$smoke_code"; test "$smoke_code" -eq 124; ! rg -i 'qml.*(warning|error)|warning.*qml|error.*qml' /tmp/orbit_task4_startup.log` — exit 124 as expected, no QML warnings/errors.
- Fresh WebAssembly configure/build: `source /tmp/emsdk/emsdk_env.sh >/dev/null && /tmp/QtWasm/6.8.3/wasm_singlethread/bin/qt-cmake -S . -B /tmp/orbit_task4_wasm -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBUILD_TESTING=OFF -DQT_HOST_PATH=/tmp/Qt/6.8.3/gcc_64 && cmake --build /tmp/orbit_task4_wasm --parallel 2` — passed. Verified non-empty `orbit-janitor.html`, `orbit-janitor.js`, `orbit-janitor.wasm`, `qtloader.js`, and `qtlogo.svg`.
- Python helpers: `python3 -m unittest discover -s scripts -p 'test_*.py'` — 5/5 passed. `git diff --check` — passed.
- No visual UI inspection, browser interaction, or real-device testing was performed. GitHub Actions status is commit-specific; check the latest pushed head before reporting it.

## 4. Owner working agreements and preferences (from chat)

These were stated or established in the 29–30 December 2026 chat and are not all in the repository documents.

### 4.1 How the owner wants work delivered

- Make **substantial, meaningful progress** in large vertical slices; do not divide work into tiny tasks or stop after one small implementation detail. "Code and only stop if you hit a hurdle" (29 Dec 2026).
- Do not stop after a plan, after adding a class, or after a compile; integrate, wire into the controller/QML, test actual behaviour, update docs. If the milestone has remaining work inside its approved scope, continue without waiting for another "continue".
- Produce **coherent, reviewable commits and PRs**; avoid excessive tiny commits and unnecessary PRs. Do not bundle unrelated changes.
- Check in only when a genuine design ambiguity needs an owner decision, a significant architecture choice cannot be resolved from the docs, a blocker prevents progress, an external action needs approval, or a milestone is complete. Consolidate related design questions into one check-in; the owner explicitly asked for the last question batch of 29 Dec to be the final set before an overnight run.
- At check-in give a concise plain-language report: what was completed, what the player can now do, what remains, what the next milestone will achieve, the decisions needed, and what was verified versus not verified.
- The owner's goal is a playable game, not an indefinitely expanding simulation framework. Prefer playable end-to-end slices over broad unintegrated systems.
- The owner dislikes repeated stops. During long autonomous runs, keep going on independent work and report blockers immediately.

### 4.2 Merge and branch policy in practice

- The owner's 29 Dec 2026 instruction: once a feature passes GitHub Actions tests it should be merged into `main` (or a `V0.2` branch if one existed) so there are not too many branches. No `V0.2` branch was ever created; the project uses `main` plus one feature branch per task. Feature branches are short-lived.
- In later sessions the working pattern was: agent creates a branch from `origin/main`, commits, pushes, opens a PR to `main` via the connected GitHub app / `gh`, checks CI on the PR head, then merges with `gh pr merge --merge --delete-branch=false` when the owner has authorised the merge (e.g. "merge it now that CI is green", "open a pull request ... and merge it"). `AGENTS.md` still requires explicit approval for each merge; do not treat earlier approvals as standing permission for unrelated merges.
- The owner himself sometimes merges Dependabot PRs and stacks/updates them onto `main`. If he says he is handling a merge, do not merge it yourself; verify the resulting `main` CI.
- After the last merge, check CI (Build and test and CodeQL) on `main`.
- Branch naming used so far: `feature/<topic>`, `fix/<topic>`; this docs branch is `docs/handoff-and-agent-context`.
- The owner granted permission for repository settings changes on 30 Dec 2026 (see section 8.4). That permission covered the changes listed there; do not make further setting changes without asking.

### 4.3 Tooling preferences

- The owner has GitHub and Linear connected in the web client and asked that skills, GitHub, and other plugins be used where useful.
- **Linear:** workspace name "Hugh McAlister" (account `hughmac0512@gmail.com`); on 29 Dec 2026 an issue-tracking project **grepm/orbit** was created at https://linear.app/grepm/project/grepmorbit-15bbccf9a83d with the owner as lead. It has **no issues yet** and was not used after creation. Linear is optional; the repository docs are still the record of truth.
- **Herdr multi-agent debate:** `AGENTS.md` describes a Herdr partner-agent debate workflow, but Herdr is not available in the Freebuff workspace. Never pretend it ran. The owner is moving to a CLI setup on an Ubuntu VM specifically to use several subagents for development and testing; when using subagents, give each a disjoint file area, a clear brief, and read every report before editing shared files.
- The owner tests the game in a browser on a Chromebook. Browser gameplay is a current delivery priority; real-device testing remains the owner's job.

### 4.4 Reporting style seen and expected

- Plain ASD-STE100-style English, short sentences, factual tone, no marketing. Report verified facts only; state unverified items explicitly.
- Standard report ending used in this chat: what changed (bullet list); checks (local build, test counts, smoke test, wasm build, CI run IDs and conclusions); "Not verified: ..." (visual UI inspection, local headless Chrome checks, real Chromebook/device testing).
- Never claim a feature is complete from compilation alone. Distinguish automated startup checks from real interactive browser gameplay.

### 4.5 Commit, identity, and PR conventions

- Git identity used in the chat workspace: `-c user.name="Hugh McAlister" -c user.email="274521025+grepm@users.noreply.github.com"`.
- Commit message style: short imperative subject line (for example "Implement split collision damage, condition warnings, satellite loss, and quit loss" or "Move repair rules into the core and add controller coverage for collisions, loss, and base drain"), followed by a body paragraph that explains what and why (often wrapped at about 72 characters). End with the footer used throughout the repository:
  ```
  🤖 Generated with Freebuff
  Co-Authored-By: Freebuff <noreply@freebuff.com>
  ```
  (Note for the CLI era: keep a footer only if your tool/instructions require an attribution footer; follow the `AGENTS.md`/tool rules in force.)
- Merge commits are produced by GitHub's merge commit (`gh pr merge --merge --delete-branch=false`), with the PR title as the subject and the PR body (or commit summary) as the message.
- PR body convention used in recent PRs: summary bullets, design decisions reference (D-numbers), tests run with counts and run IDs, and explicit unverified items.
- Do not commit `build/`, `build-wasm/`, `tools/`, `scripts/__pycache__/`, logs, `.env*`, or temporary harnesses (`.gitignore` covers these; `/tools/` is ignored).

---

## 5. Design decisions and rules: chat-only context and current status

All owner answers from 29–30 December 2026 are recorded in `DESIGN.md` under D-071 to D-132; nothing from the answer batches is missing from the register. The items below are the context, consequences, and constraints around them that existed only in chat.

### 5.1 Master directive constraints (29 Dec 2026 handover message)

The owner supplied a long "master project handover and autonomous development directive". Its rules are partly in `AGENTS.md`/`ROADMAP.md`; the following points are worth keeping in view:

- Source of truth: `DESIGN.md` is authoritative for gameplay; distinguish confirmed decisions, confirmed directions with open details, proposals, implemented features, and temporary engineering placeholders. Never silently turn an implementation convenience into a permanent mechanic. If docs disagree with code or GitHub state, investigate and correct rather than assuming.
- **Mandatory uncertainty rule:** if an implementation needs a decision not clearly established in `DESIGN.md` or explicitly approved by the owner: stop before implementing the dependent behaviour, explain exactly what is uncertain and why it matters, present the smallest number of reasonable alternatives, ask, and wait. Do not guess, infer approval from an earlier assistant suggestion, or hide an assumption in code. Continue independent work in the meantime.
- Transfers must change orbital state through simulation; never teleport or directly assign an orbit. Manual trajectory plotting is intended later; final solver and waypoint-to-orbit mapping stay unresolved.
- Do not invent final thrust curves, fuel rates/capacities, component performance, slots/compatibility, cargo capacity, capture probabilities, scoop dimensions, collision/damage values, route geometry, base power/failure thresholds, save-format rules, humanity's disappearance, or the Titan ending.
- Flight computer: irritated, dry, sarcastic, occasionally hostile, technically capable, unhappy about being trapped; not a cheerful virtual assistant and not constantly making generic jokes. Its development is gradual and understated; it should not abruptly become sentimental. Dialogue should carry useful warnings, technical information, discoveries, commentary.
- Narrative: Earth appears abandoned or unreachable; the satellite keeps doing its assigned work; the long-term goal is to reach a surviving human colony on Titan and establish contact; a teenager on the colony is part of the transmission thread; Mars is an optional expedition or intermediate destination, not the colony. The history of humanity's disappearance and the exact Titan ending are undecided.
- Gameplay pillars: continuous orbital flight/navigation; debris collection and salvage; component management and maintenance; fuel, mass, and resource trade-offs; persistent orbital base; expedition preparation, risk, and recovery; environmental storytelling and discoveries; the flight computer.
- Confirmed salvage direction: default passive scoop capture; hard mode uses timed active crab-claw-style scoops and is selectable from the beginning; large objects need multiple salvage passes; salvage value and route risk should influence decisions.
- Hard rules already in the docs: `A`/`D` or `H`/`L` are the lateral steering keys; `W`/`S` are **not** normal flight controls (they only move the station menu selection while docked). Manual trajectory plotting is intended with `P`, `W`/`A`/`D` to move a cursor and `Enter` to place waypoints, `Enter` twice to finalise (Milestone E; not implemented; cursor-to-orbit mapping unresolved).
- Milestones A–G and exit criteria are in `ROADMAP.md`. Milestone A–C slices are implemented; the campaign loop (D), full navigation (E), campaign/world systems (F), and polish/distribution (G) remain.
- Engineering rules: use current Qt 6.8 / C++ documentation; follow existing architecture; add deterministic tests; keep Linux and WebAssembly CI passing; update README, STATUS, ROADMAP, and technical docs when implementation changes; verify CI against the latest commit SHA; preserve existing work; do not merge or deploy without explicit approval.

### 5.2 D-129 to D-132 (owner answers, 30 Dec 2026) — implemented and merged

- **D-129 collision split:** one collision splits damage: 75% to the frame and 25% to installed parts (`CollisionFrameShare = 0.75`, `CollisionInstalledPartsShare = 0.25`). The installed-parts share is split equally across the eight slot parts and the fixed PDU (one ninth each); empty slots take no share. The scrap-mix multiplier applies to the frame share only. Provisional collision radius 120 km, reference speed 2 km/s. Impact messages name part damage and any destroyed parts.
- **D-130 warnings and failure rule:** condition warnings at 80%, 50%, 30% for the frame and for each installed part separately (`ConditionWarningThresholds{0.80, 0.50, 0.30}`); each part is tracked separately so a repair lets a later drop warn again. The satellite is lost while flying when all eight slots and the PDU are below 10% condition (`ComponentFailureConditionThreshold = 0.10`); destroyed parts and empty slots count as below 10%; the frame is excluded from this check (frame at 0% already loses the satellite). Launch is not refused; the check runs in flight after any condition change (`evaluateFlightFailure`).
- **D-131 confirmed provisional rules:** New Run starter stock, the "cannot dismantle the last satellite" guard, and the PDU launch requirement were confirmed as implemented. The fixed PDU is station-repair only; emergency in-flight repair (`R`) works on installed slot parts only, once per part per flight, from loose cargo stock. A destroyed PDU is replaced with a built spare. The old `emergencyRepairPdu`/`pduUsed` paths were removed.
- **D-132 quit semantics:** quitting during an active flight (QUIT button or closing the window, `Main.qml` `onClosing: simulationController.quitApplication()`) marks the active satellite as lost debris and saves that before exit (through `prepareForQuit`); the next start resumes at the station without it. A manual save during flight is still refused (the last station save is the recovery point). Quitting from the station does not lose a satellite.
- **Balance consequence recorded in the docs:** with the provisional 75/25 split across nine installed components (the eight slots plus the PDU), the frame reaches 0% first (about 3.7% installed-part loss by then), so installed-part warnings and the all-parts-below-10% loss rule rarely trigger from collisions alone. A later balance change or another damage source is needed if the owner wants those rules to matter in normal play. This was reported to the owner; no change was requested.

### 5.3 Provisional values in the current build (D-125; all are "not final")

These are engineering placeholders recorded in `DESIGN.md`/`ROADMAP.md`/`README.md`; listed here so agents do not mistake them for final values:

- Prototype flight: 20 kg tank, 10 kg initial propellant, 100 N thrust, 0.02 kg/s flow, 100 kg non-propellant mass, 24,000 steps per transfer, two lateral-arc plans, 120x coast time scale, 7,000 km circular test orbit, 120 s real-time transfer ceiling.
- Salvage: 400 km capture radius, 1.10x release hysteresis, 20 kg cargo limit, three passes for large debris, nine-object D-125 test scenario, 65 kg total yield. Each yield chunk fits the 20 kg limit; the whole field takes multiple loads and includes the provisional parts/materials needed to rebuild the starter frame and prepare another expedition.
- Station/docking: 7400 km station orbit radius, initial angle 0.4655 rad, 450 km station docking radius.
- Collision/damage: 120 km collision radius, 2 km/s reference speed, 75/25 split, 80/50/30 warning bands, 10% all-parts threshold, destruction at 0% condition.
- Base: power 100, drain 1 unit per simulated hour, warnings at 25% and below, no failure.
- Preparation kit: 1 kg Scrap Metal base + 0.5 kg Scrap Metal per filled slot + 1 kg Electronics. (An earlier 4 kg + 1 kg per slot kit exhausted scrap after five flights and deadlocked the loop; it was replaced.)
- Spare PDU recipe: 4 kg Ordinary Metal + 1 kg Electronics.
- Starter stock after New Run: Scrap Metal 40 kg, Ordinary Metal 60 kg, Metal Sheeting 20 kg, Electronics 10 kg, Cables 6 kg, Insulation 6 kg.
- Recipe, part, quality, rarity, and repair values are listed in `DESIGN.md` (D-111, D-114, D-115, D-125) and `ComponentCatalog`/`BaseCampaign`; treat all as provisional.

### 5.4 Browser-preview corrections from the owner (implemented on PR #21)

- Debris appeared to travel with the satellite; prototype debris now follows crossing elliptical orbits with different periods so the satellite meets each object once per orbit and must come around again (`test_prototype_salvage`).
- Time felt too slow; the coast rate was raised from 30x to the provisional 120x.
- These were prototype corrections, not final balance.

---

## 6. Implementation state by module

Use this as a map; the code is the final word.

### 6.1 `src/core/` (Qt-free, C++20)

- Simulation and orbital parts: `SimulationClock`, `OrbitalSimulation`, `OrbitalDebris`, `OrbitalRuntime`, `OrbitalElements`, `TransferPacing`, `LateralSteering`, `ThrustPhysics`, `FlightCommandController`, `PropellantTank`, `PropulsionController`, `TransferBurnSequence`, `PacedTransferExecution`, `PrototypeNavigation`, `OrbitalTrajectory`, `ManualFlightController`.
- Salvage: `CargoHold`, `SalvageField`, `PrototypeSalvage`.
- Station/campaign: `ComponentCatalog` (slot kinds, eight-slot layout, frame variants, part definitions, recipes, kit, repair rules), `ComponentState`, `ComponentInventory`, `SatelliteAssembly`, `SatelliteMass`, `BaseCampaign` (storage, hangar, building, repairs and quotes, collision split/apply, warning level, failure check, station repairs, `EmergencyRepairTracker` with only `slotUsed`, lost-satellite records, base drain, docking-radius helper, line-based serialization/parse).
- Core rule ownership: shop recipe text and station repair quotes come from core functions (`quoteFrameRepair`, `quotePduRepair`, `quoteSlotRepair`); the controller must call them and not repeat costs, gains, materials, or stock logic. Do not reintroduce duplicated rules.
- Core must not include Qt headers, read files, do drawing, or handle keyboard input. No hidden randomness; any future randomness must use an explicit seeded source.
- The core has a member named `slots` (struct field). CMake sets `QT_NO_KEYWORDS` globally because of this; Qt code uses `Q_SIGNALS`, `Q_SLOTS`, `Q_EMIT`. Do not remove `QT_NO_KEYWORDS`, and do not use `signals`/`slots`/`emit` as Qt keywords in headers included together with Qt headers.

### 6.2 `src/app/SimulationController` and apps

- Owns the QTimer/QElapsedTimer adapter, stowed/running/paused state, fixed-step advance, manual flight, salvage capture, prototype navigation previews, collision checks, station docking, station menu model, save/load, base storage panel, launch, repairs, dismantling, fitting/removing parts, spare PDU, emergency repair, lost-satellite deployment and recovery, base drain warning, and flight-computer messages.
- Save path: `QStandardPaths::AppDataLocation` application data directory, or the `ORBIT_JANITOR_SAVE_DIR` environment override (tests and development). Files: `campaign.save` and one `campaign.backup`. Writes use `QSaveFile` and rotate the previous save into the backup. Loading rejects files over 1 MiB, validates every field in the Qt-free parser (rejects invalid `PDU` values other than 0/1, `ACTIVE` parse failures, negative loss times), falls back to the backup when the primary file is missing or damaged, and reports a new campaign only when neither file is valid. Manual save is refused during an active expedition. Save text keys include `TIME`, `LOSSSAT`, `LOSTSTATE`, `LOSTPDU`, `LOSTSLOT`, `END_LOSSSAT`; older saves without those lines still load.
- **Test hooks** are compiled only when `ORBIT_ENABLE_TEST_HOOKS` is defined; `tests/CMakeLists.txt` sets it for `orbit_app_tests` only. Hooks: `advanceBasePowerForTest`, `addCollisionContactForTest`, `runCollisionCheckForTest`, `setFrameConditionForTest`, `setPartConditionsForTest`, `slotConditionForTest`, `pduConditionForTest`, `evaluateFlightChecksForTest`, `prepareQuitForTest`. Test collision IDs start at `nextTestCollisionId_ = 900000`. Do not call `QCoreApplication::quit()` during tests; use `prepareQuitForTest` instead.
- Application entry point: `src/app/main.cpp`; QML module embedded through `qt_add_qml_module`.

### 6.3 `qml/`

- `Main.qml`: window, viewport/telemetry composition, top bar (SETTINGS, SAVE, STATION, NEW RUN, QUIT), station menu overlay, `onClosing: simulationController.quitApplication()`.
- `StationMenu.qml`: keyboard-driven station menu overlay; renders controller model (`stationScreen`, `stationHeader`, `stationMenuItems`, `stationMenuIndex`; actions `menuUp`, `menuDown`, `menuActivate`, `menuBack`).
- `FlightKeyboardHandler.qml`: A/D and H/L sustained steering; Space deploy/pause/resume; X stow; R emergency repair; M station menu while stowed and close at the main station screen; `[`/`]` plan selection; Enter commit; Backspace abort; docked Up/Down or W/S move, Enter activates, Escape/Backspace back. It ignores auto-repeat, resolves opposing keys to neutral, clears held state on focus loss, locks manual steering during an automatic transfer, and ignores flight keys while docked.
- Panel buttons use `Qt.NoFocus` so clicking does not steal flight focus.
- QML is presentation and input only. Do not compute physics or duplicate rules there.

### 6.4 Tests and helper scripts

- `tests/test_base_campaign.cpp`, `tests/test_prototype_salvage.cpp`, `tests/test_salvage_field.cpp`, and other `test_*.cpp` — plain C++ test executables, no framework, deterministic, run through CTest. `test_base_campaign` includes save round-trip with campaign time and lost-satellite records/summaries, parser rejection cases, repair quote matching actions, collision split, warning levels, failure check, station-only PDU repair.
- `tests/test_simulation_controller.cpp` — Qt Test with headless `QCoreApplication`; uses `ORBIT_JANITOR_SAVE_DIR` with `QTemporaryDir` (set and unset with `qputenv`/`qunsetenv`). Covers station menu flow, save/backup/load, backup fallback, no-save startup, refused in-flight save, New Run confirmation, launch, emergency repair, collision frame wear/contact latching, lost-satellite station summaries/launch and recovery feedback, partial and per-record completion, save/load, base power drain and warning, docking panel, menu order, Settings refusal in flight, etc.
- `tests/tst_flight_keyboard_handler.qml` — Qt Quick Test, offscreen software backend, real key events against `FlightKeyboardHandler`.
- `scripts/check_wasm_browser_smoke.py`, `scripts/check_wasm_browser_interaction.py`, `scripts/test_check_wasm_browser_smoke.py` — CI browser checks; helper unit tests (`python3 -m unittest discover -s scripts -p 'test_*.py'`, 5 tests). Servers bind to `127.0.0.1`.

---

## 7. Build, test, and validation recipes

### 7.1 Native build on an Ubuntu VM (owner's target setup)

On Ubuntu 24.04 (matching CI) with a normal user that can install packages, the simplest setup is Qt 6.8.3 plus CMake, Ninja, and a C++20 compiler, or the aqtinstall route below if you cannot use the system package manager or want the exact CI version. CI installs Qt with `jurplel/install-qt-action` (`version: 6.8.3`, `host: linux`, `target: desktop`, `arch: linux_gcc_64`, cache on) and runs:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
# startup smoke: runs the app offscreen for a few seconds; QML warnings/errors fail it
ctest --test-dir build --output-on-failure
```

The application needs Qt Quick, Quick Controls, Quick Layouts, Test, and Quick Test modules. On a desktop VM, running `./build/orbit-janitor` opens the window for manual play testing; save files go to the Qt application data directory unless `ORBIT_JANITOR_SAVE_DIR` is set.

### 7.2 Non-root container recipe (used in the Freebuff sandbox)

The chat sandbox is a non-root Ubuntu 24.04 container without Qt, CMake, or system graphics/font libraries. Everything was installed under `/tmp` (excluded from the repo). **System packages and `/tmp` do not survive a Freebuff checkpoint/restore**; reinstall after a restore. On a persistent Ubuntu VM, put the toolchain outside the repository (for example `$HOME/toolchains`) and keep it out of git.

Native toolchain:

```sh
python3 -m venv /tmp/qtvenv
/tmp/qtvenv/bin/pip install -q aqtinstall cmake ninja
/tmp/qtvenv/bin/aqt install-qt linux desktop 6.8.3 linux_gcc_64 -O /tmp/Qt
# Missing system libraries (graphics, X11, fontconfig, etc.) were downloaded as .deb files
# and extracted without root into /tmp/sysroot; the repo does not record the exact package list.
```

Configure, build, and test (the exact configure invocation used; `OpenGL` paths point at the extracted sysroot):

```sh
export LD_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu
/tmp/qtvenv/bin/cmake -S . -B /tmp/orbit_build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DCMAKE_PREFIX_PATH=/tmp/Qt/6.8.3/gcc_64 \
  -DCMAKE_MAKE_PROGRAM=/tmp/qtvenv/bin/ninja \
  -DCMAKE_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu \
  -DOPENGL_gl_LIBRARY=/tmp/sysroot/usr/lib/x86_64-linux-gnu/libGL.so \
  -DOPENGL_glx_LIBRARY=/tmp/sysroot/usr/lib/x86_64-linux-gnu/libGLX.so \
  -DOPENGL_opengl_LIBRARY=/tmp/sysroot/usr/lib/x86_64-linux-gnu/libOpenGL.so \
  -DOPENGL_INCLUDE_DIR=/tmp/sysroot/usr/include
/tmp/qtvenv/bin/cmake --build /tmp/orbit_build --parallel 2
cd /tmp/orbit_build && /tmp/qtvenv/bin/ctest --output-on-failure
```

Test run takes about 51–53 s (`orbit_app_tests` is the longest, about 50 s). On a full Ubuntu desktop VM with Qt 6.8.3 and system libraries installed, the plain `cmake -S . -B build` commands from section 7.1 are enough.

Offscreen startup smoke test (expected: stays up for the 5 s timeout, exit code 124, no QML errors; a single `Fontconfig error: Cannot load default config file` line is expected in the sandbox):

```sh
timeout 5s env QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  LD_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu \
  /tmp/orbit_build/orbit-janitor -platform offscreen
```

The CI smoke test fails on QML warnings/errors; the local command above only shows whether the app stays up and logs QML errors.

Python helper tests (run from the repo root):

```sh
python3 -m unittest discover -s scripts -p 'test_*.py'
```

### 7.3 WebAssembly build

CI uses Emscripten 3.1.56 and Qt 6.8.3 `wasm_singlethread`. The sandbox recipe (about 250 MB of downloaded Qt; `aqt` was installed into `/tmp/qtvenv` as above):

```sh
# Emscripten SDK 3.1.56 (clone and install; run in background because it takes minutes)
git clone -q --depth 1 https://github.com/emscripten-core/emsdk.git /tmp/emsdk
cd /tmp/emsdk && ./emsdk install 3.1.56 && ./emsdk activate 3.1.56

# Qt WebAssembly
/tmp/qtvenv/bin/aqt install-qt all_os wasm 6.8.3 wasm_singlethread -O /tmp/QtWasm

# Configure and build (qt-cmake needs cmake on PATH; host Qt tools come from the native Qt)
source /tmp/emsdk/emsdk_env.sh
export PATH=/tmp/qtvenv/bin:$PATH
Q=/tmp/QtWasm/6.8.3/wasm_singlethread
chmod +x "$Q/bin/qt-cmake"
"$Q/bin/qt-cmake" -S . -B /tmp/orbit_build_wasm -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel -DBUILD_TESTING=OFF \
  -DCMAKE_MAKE_PROGRAM=/tmp/qtvenv/bin/ninja \
  -DQT_HOST_PATH=/tmp/Qt/6.8.3/gcc_64
/tmp/qtvenv/bin/cmake --build /tmp/orbit_build_wasm --parallel 2
```

The build must produce the five runtime files (`orbit-janitor.html`, `orbit-janitor.js`, `orbit-janitor.wasm`, `qtloader.js`, and the Qt splash/logo asset). Local wasm builds verify compilation and packaging only; the headless Chrome startup and keyboard interaction checks run in CI. Cloudflare/Page hosting is not set up; the manual Pages workflow is in `.github/workflows/deploy-browser-preview.yml` and documented in `docs/BROWSER_PREVIEW.md`.

---

## 8. GitHub access, tooling, and repository settings

### 8.1 Token and `gh`

- The GitHub token is stored only as the Freebuff project secret named **`grepm_orbit_freebuff`** (a fine-grained token for the `grepm` account; repository permission reported as admin; Actions read worked; the owner later added Dependabot alerts read permission). Never write the token value into a file, a command, or chat.
- In a shell, map the secret to `GH_TOKEN` for the current command only:
  ```sh
  export GH_TOKEN="$grepm_orbit_freebuff"
  ```
- `gh` 2.108.0 was downloaded as a release binary to **`tools/bin/gh`** (untracked; `/tools/` is in `.gitignore`). Call it by path (`tools/bin/gh ...`) if it is not on `PATH`. Reinstall it from the GitHub CLI release tarball on a new VM if missing. `gh auth login` cannot open a browser in this environment; use the environment token.
- What the token could not do (30 Dec 2026): the secret-scanning alerts endpoint returned 403. Secret scanning and push protection are enabled on the repository; alert status must be checked by the owner in the Security tab. With Dependabot alerts now enabled and the token permission added, alerts can be read.

### 8.2 Checking CI and PRs

List recent `main` runs:

```sh
tools/bin/gh run list --repo grepm/orbit --branch main --limit 6 \
  --json databaseId,headSha,status,conclusion,name,event,workflowName
```

Read a run's top-level status and jobs:

```sh
tools/bin/gh run view <run-id> --repo grepm/orbit --json status,conclusion,jobs
```

Parse the JSON with Python and read the top-level `status`/`conclusion` and each job's `name`, `status`, `conclusion`. Do not `grep` the raw JSON for `"status":"completed"`: the same string appears in step entries and breaks polling loops. Job names: `Linux / Qt 6.8`, `Browser / Qt 6.8 WebAssembly`; CodeQL jobs: `Analyze (actions)`, `Analyze (python)`, `Analyze (c-cpp)`.

Useful checks:

```sh
tools/bin/gh pr list --repo grepm/orbit --state open --limit 10 \
  --json number,title,headRefName,mergeable,mergeStateStatus
tools/bin/gh pr checks <number> --repo grepm/orbit
```

Feature-branch PRs get both workflow runs (`pull_request` and `push` on the head). Merge with `tools/bin/gh pr merge <number> --repo grepm/orbit --merge --delete-branch=false` only when the owner has authorised that merge and CI on the head is green. After a merge, check the Build and test run and the CodeQL run on the new `main` commit.

### 8.3 Connected GitHub app

The web client has the GitHub app connected as account `grepm` (`github_argive-wedged`). `cloud_git` can fetch, pull, push, and open pull requests for the connected repository `grepm/orbit` (starting branch `main`). Use `cloud_git` for push and PR creation; use plain `git` locally and `gh pr merge` for merging. If a push is rejected, merge, never force-push.

### 8.4 Repository settings applied with owner permission (30 Dec 2026)

Recorded in `docs/REPOSITORY_HEALTH.md`:

- Dependabot alerts enabled (no open alerts) and Dependabot security updates enabled.
- CodeQL default setup for C/C++, Python, and Actions (default query suite, weekly schedule); first run passed with 0 alerts.
- Required action SHA pinning enabled (`sha_pinning_required: true`); every workflow action is pinned to a full commit SHA with the release tag in a comment. `.github/dependabot.yml` opens weekly `github-actions` update PRs.
- `main` branch protection, added after the menu-fix PR merge: requires a pull request and strict passing checks `Linux / Qt 6.8` and `Browser / Qt 6.8 WebAssembly`; `enforce_admins` is false; force pushes and branch deletion are blocked.
- GitHub Pages: not enabled. The manual-only Pages workflow keeps `contents: read` at workflow level, gives the build job only `pages: read`, and gives `pages: write` and `id-token: write` only to the deploy job. Public deployment remains approval-gated.

---

## 9. Code, test, and documentation conventions

- **Core/app/QML boundaries:** authoritative state and rules in `src/core`; adapter logic in `SimulationController`; QML only presents and maps keys. Core functions own recipe text and repair quotes. No Qt in core; no file I/O in core; no physics in QML.
- **Keywords:** `QT_NO_KEYWORDS` is defined for all targets in the top-level `CMakeLists.txt`; use `Q_SIGNALS`, `Q_SLOTS`, `Q_EMIT`. Do not use `slots` as a Qt keyword.
- **Test hooks:** keep them under `ORBIT_ENABLE_TEST_HOOKS`, named `...ForTest`, used only by `orbit_app_tests` (CMake sets the define there only). Prefer a hook over calling `QCoreApplication::quit()` in tests (`prepareQuitForTest`). Keep deterministic test collision IDs in the 900000 range.
- **Tests:** add or update deterministic tests with every behavioural change: core tests for rules (plain C++ executables registered in `tests/CMakeLists.txt`), Qt Test controller tests for wiring and state, Qt Quick Test for keyboard handling. Use a `QTemporaryDir` with `ORBIT_JANITOR_SAVE_DIR` for save tests and unset it afterwards. Do not skip, weaken, or hide failing checks.
- **Save layer:** atomic writes (`QSaveFile`), single backup snapshot, 1 MiB limit, validate every parser field, fall back to backup, report load failures accurately, refuse manual save in flight. Version/line format keys are upper-case (`TIME`, `LOSSSAT`, `LOSTSTATE`, `LOSTPDU`, `LOSTSLOT`, `END_LOSSSAT`).
- **Naming:** classes and files are PascalCase in `src/core` and `src/app` (class name matches header); controller properties, methods, and signals are camelCase; test hooks end in `ForTest`; core constants use PascalCase in namespace/class scope (for example `CollisionFrameShare`, `CollisionInstalledPartsShare`, `ConditionWarningThresholds`, `ComponentFailureConditionThreshold`); QML components are PascalCase `.qml` files under `qml/components/`; tests are `tests/test_*.cpp` and `tests/tst_*.qml`; CMake targets are `orbit_app_tests`, `orbit_qml_tests`, and the app `orbit-janitor`; docs are upper-case `*.md` under `docs/`.
- **Documentation updates with any behaviour change:** `DESIGN.md` (decision register plus the relevant section and change log), `README.md` (controls, implemented list, placeholders), `STATUS.md`, `ROADMAP.md`, `docs/ARCHITECTURE.md`, `docs/DEVELOPMENT_STATUS.md`, and `docs/HANDOFF.md` if working agreements, tooling, or state change. `docs/REPOSITORY_HEALTH.md` is a dated review; update it only when a review is repeated or a tracked item closes.
- **Provisional values:** label them as provisional/not final in code comments, docs, and reports; keep them in one place in the core where practical; cite the D-125 decision.
- **Commits and PRs:** see section 4.5. Stage only the files of the change; check `git diff` and `git log` before committing; use a heredoc for the commit message; do not push unless asked or the task includes pushing.

---

## 10. Rejected approaches and removed designs

- Free-flight controls with `W`/`S` as normal flight controls; teleporting or directly assigning orbits to fake manoeuvres; these are rejected in `DESIGN.md`.
- A separate JavaScript gameplay implementation for the browser; QML or JavaScript owning physics or game rules; rewriting the core in another engine or framework.
- Omarchy/Quickshell as a runtime requirement; the old Quickshell prototype files (`BarWidget.qml`, `GameView.qml`, `Panel.qml`, `OrbitModel.js`, `manifest.json`) and stale backups were removed from the tree on 30 Dec 2026 and remain only in Git history.
- A `V0.2` branch (suggested by the owner early on) was never created; work goes to `main` via short-lived feature branches and PRs.
- The earlier preparation-kit formula of 4 kg Scrap Metal + 1 kg per filled slot deadlocked the loop after five flights; rejected and replaced by 1 kg base + 0.5 kg per slot + 1 kg Electronics.
- Emergency in-flight repair of the fixed PDU (`emergencyRepairPdu`, `pduUsed`) was removed: PDU is station-repair only (D-131).
- Save handling that wrote in place, ignored the backup on load, reported a failed load as success, or had no size limit; all rejected and replaced by the hardened save layer.
- Serving CI smoke-test builds on all interfaces (`python3 -m http.server` without `--bind 127.0.0.1`); rejected.
- Workflow actions pinned to moving tags instead of commit SHAs; rejected (SHA pinning is now required).
- The AGENTS.md Herdr debate workflow could not be exercised in this workspace (Herdr unavailable); do not invent debate transcripts or claim it ran.

---

## 11. Known limits of the current build

- Final balance values are not set; all numbers above are provisional.
- The provisional debris field now yields instances from all eight first-version slot families. Controller tests exercise multiple 20 kg-limited sorties, cargo unload, replacement construction and launch after losing the starter satellite, and campaign save/load. Lost-satellite recovery still works once another launch-ready satellite exists. The expanded field remains provisional test content, not final salvage rules or balance.
- The station menu now shows recorded lost-satellite age/orbit and recovery hints, and launch/salvage messages identify lost debris. Recovery attribution removes only a completed record's own debris. The model regenerates its D-125 lost-satellite debris when a later flight deploys; partially recovered pieces within a flight remain in that field. This reflects existing record/object generation and does not add recovery-rate or part-loss rules.
- With the 75/25 collision split, the frame reaches 0% before installed parts reach the warning bands (about 3.7% installed-part loss); installed-part warnings, part destruction, and the all-parts-below-10% loss rule rarely trigger from collisions alone.
- Base power has only a provisional linear drain (1 unit per simulated hour from 100, warning at 25% and below) and can never fail; base power storage, consumers, degradation, time-while-away, failure thresholds, and emergency recovery are unresolved.
- Achievements and Easter eggs are placeholders only; no content.
- No generated route recommendations or manual trajectory plotting; the prototype navigation slice has two fixed lateral-arc plans. Transfer previews are private simulations and never mutate the live flight.
- Manual waypoint plotting (`P`, `W`/`A`/`D` cursor, `Enter` waypoints, `Enter` twice finalises) is designed in `DESIGN.md` but not implemented; cursor-to-orbit mapping is unresolved.
- Passive capture pauses during an automatic transfer burn while debris keeps moving; manual steering is locked during a transfer. Hard-mode active crab-claw scoops are not implemented.
- Browser real-device testing (Chromebook feel, storage, background-tab timing) has not been done. Visual UI inspection, local headless Chrome checks, and real-device testing remain unverified for the current local commits. Historical CI covered headless startup and keyboard interaction only for the exact pushed SHAs recorded in those historical entries.
- The current combined success path is verified by automated local tests; check GitHub Actions on the latest pushed head, and note that no human visual playthrough was done in this workspace.
- Documentation now reflects the current baseline and local task branches (see section 14.2).

---

## 12. History audit: what was missing from the repository

This handoff was created after auditing the full 29–30 December 2026 chat against the repository. The following items were discussed in chat but were not written into the repository before this file (all are now recorded here, and the guardrail summary is in `AGENTS.md`):

1. **GitHub token access method:** the project secret name `grepm_orbit_freebuff`, the `export GH_TOKEN="$grepm_orbit_freebuff"` pattern, the token's permissions, and the fact that secret-scanning alerts could not be read with it (403) while secret scanning and push protection are enabled.
2. **`gh` tooling:** version 2.108.0, installed at untracked `tools/bin/gh`, how it was installed, that `gh auth login` cannot use a browser, and the CI polling commands and the JSON-parsing pitfall with step entries matching `"status":"completed"`.
3. **Local Ubuntu toolchain recipe:** the non-root aqtinstall-based Qt 6.8.3 desktop and `wasm_singlethread` installs, the `tools_openssl_x86_64` tool, the `/tmp/sysroot` extracted-library workaround and exact configure flags, `/tmp/qtvenv` CMake 4.5.2/Ninja, Emscripten 3.1.56 install commands, the `qt-cmake` recipe with `QT_HOST_PATH`, and the fact that `/tmp` and system packages do not survive a Freebuff checkpoint.
4. **Repo settings and protection specifics:** Dependabot alerts/security updates, CodeQL default setup details (C/C++, Python, Actions; default query suite; weekly; 0 alerts), SHA pinning requirement, and the `main` protection details (`enforce_admins` false, strict required checks, force push/deletion blocked, added after the menu-fix PR merge); the owner's permission for settings changes was a one-time 30 Dec authorisation, not standing permission.
5. **Owner working agreements:** merge green features promptly to avoid branch sprawl; keep one short-lived feature branch per task; the pattern of owner-authorised merge when CI is green; the owner sometimes merges Dependabot PRs himself; coherent batches over tiny commits; autonomous work with one consolidated check-in; check-in report format; plain English and the "verified / not verified" reporting style; the rejection of repeated "continue" prompts and repeated stops.
6. **Master-directive constraints not in the docs:** the mandatory uncertainty procedure (stop, explain, alternatives, wait; continue independent work), the ban on converting placeholders into mechanics, the flight computer tone details (gradual, understated, not constantly joking, never abruptly sentimental), the "playable game, not an indefinitely expanding simulation framework" goal, the rule that a headless startup check is not interactive browser validation, and the "use current Qt 6.8/C++ docs" rule.
7. **Design-control and platform facts:** `W`/`S` are not flight controls; manual plotting keys and the unresolved cursor mapping; hard-mode crab-claw selectable from the beginning; Arch/AUR target and Omarchy optional; browser desired because no Arch Linux is available for testing.
8. **D-129 to D-132 details and consequences:** the exact definitions of the split and thresholds, the frame-excluded failure check, launch not refused, station-only PDU repair, the removed emergency PDU repair paths, quit-in-flight save-before-exit behaviour, and the balance consequence (frame reaches 0% first; warnings rarely trigger).
9. **Provisional values currently in the build** (section 5.3) and the rejected earlier preparation kit that deadlocked the loop.
10. **Linear:** workspace "Hugh McAlister", project **grepm/orbit** created with link https://linear.app/grepm/project/grepmorbit-15bbccf9a83d, no issues, unused since.
11. **Freebuff workflow facts for multi-agent CLI migration:** Herdr is unavailable in the Freebuff workspace so the AGENTS.md debate workflow could not run; multiple subagents were used for read-only audits (disjoint areas, reports read before editing); the remaining work must be split by disjoint ownership when using subagents.
12. **Dependabot PR review details:** the four PRs, the SHAs matched their tags, #24 was exercised by CI while #22/#23/#25 touch only the manual deploy workflow, the `.nojekyll` hidden-file problem with `upload-pages-artifact` v4+ and the `include-hidden-files: true` fix on the "Upload Pages artifact" step, suggested merge order #22, #23, #24, #25, and the owner's plan to stack and update the PRs before merging (section 15.1).
13. **Code/test conventions not stated in the docs:** the `QT_NO_KEYWORDS`/`Q_SIGNALS`/`Q_SLOTS`/`Q_EMIT` rule and the reason (core member named `slots`), the `ORBIT_ENABLE_TEST_HOOKS` hook list and the `prepareQuitForTest` pattern, test collision IDs starting at 900000, the `ORBIT_JANITOR_SAVE_DIR` override and save keys, the naming conventions, the convention that core owns recipe/repair-quote rules after PR #27, and the commit message/identity/footer conventions.
14. **Chat-only verification details:** local test durations and counts, the expected offscreen-smoke exit code 124 and Fontconfig warning, the CI run IDs and conclusions on `main` and PR #28, and the full list of unverified items.
15. **Pending open creative work:** the item-4 brainstorm (Achievements and Easter eggs content, final balance values, base power/upkeep/failure rules) and the questions deferred to it.

---

## 13. Open questions and pending design work

`DESIGN.md` sections 17.1–17.8 hold the full open-question list. The groups needing owner decisions before dependent code can be written:

1. **Base and campaign (17.1):** base systems beyond solar power, power storage, generation/consumption/display, degradation, time while away/closed, warnings before failure, emergency recovery, base upgrades, docking radius (currently provisional 450 km), save-slot count and backup scope, Achievements/Easter eggs placement. (D-111 to D-132 resolved some details provisionally.)
2. **Flight and physics (17.2):** coordinate system and units, lateral steering representation, final thrust/inertia/fuel rules, route calculation and execution, pacing preference control, invalid-route handling, transfer abort, insufficient-fuel handling.
3. **Navigation controls (17.3):** route cycling modifiers, cancel/exit keys, route labels and count, waypoint editing/removal, invalid-route confirmation, CPU limits on waypoint count/complexity.
4. **Salvage (17.4):** capture envelope per scoop, storage capacity, station storage radius, automatic collection, component vs material display, final large-object passes, break-apart/drift, risk/reward calculation.
5. **Components and construction (17.5):** final recipe contents/units, per-frame slots, material durability effects, quality/rarity/statistics, first-version member list, starter satellite, in-flight repairs, dismantling, fuel-bank/fuel mass relationship.
6. **Failure and recovery (17.6):** final collision balance and other failure conditions, lost-satellite recovery window and rates, part-loss criteria, main-enclosure protection, base collision, lost cargo, CPU low/medium/high thresholds and search grids. D-129/D-130/D-132 answered the collision split, warning bands, all-parts rule, and quit semantics provisionally.
7. **Narrative and progression (17.7):** humanity's disappearance, Titan colony origin, the teenager, flight-computer change, Mars role, Titan ending, post-contact play.
8. **UI, presentation, platform (17.8):** window/playfield/panel dimensions, palette/theme fallback, CRT default, Omarchy theme scope, browser future, hosting/deployment/storage/performance rules, desktop packaging, optional Quickshell plugin.
9. **Pending brainstorm (owner said "We will brainstorm" on 30 Dec 2026):** Achievements and Easter eggs content; final balance values; base power/upkeep/failure rules. This is the next design conversation, not urgent code work.

---

## 14. Pending routine work

### 14.1 Dependabot PRs #22–#25 (status 30 Dec 2026)

| PR | Update | Files touched | Status |
|---|---|---|---|
| #22 | `actions/configure-pages` 5.0.0 → 6.0.0 | `deploy-browser-preview.yml` only | merged into `main` (`3dd41ad`) |
| #23 | `actions/upload-pages-artifact` 3.0.1 → 5.0.1 | `deploy-browser-preview.yml` only | merged into `main` (`cdfc6b2`) |
| #24 | `mymindstorm/setup-emsdk` 14 → 16 | `ci.yml` and deploy workflow | merged into `main` before baseline `1ab4245` |
| #25 | `actions/deploy-pages` 4.0.5 → 5.0.1 | `deploy-browser-preview.yml` only | merged into `main` (`d44b65f`) |

- Review result: each diff changes only one pinned SHA, and each SHA matches its release tag.
- **The `.nojekyll` fix:** `upload-pages-artifact` v4 and later omit hidden files, so `web-dist/.nojekyll` (created by the build step) would be left out. The follow-up PR adds `include-hidden-files: true` under the `with:` block of the "Upload Pages artifact" step in `.github/workflows/deploy-browser-preview.yml`.
- All Dependabot PRs #22–#25 and the Pages hidden-file fix are included in `main` at `1ab4245`. Historical checks do not validate Task 4; check Actions on the current pushed head.

### 14.2 Documentation and handoff status

Task 3 updated README, STATUS, ROADMAP, DESIGN, ARCHITECTURE, DEVELOPMENT_STATUS, REPOSITORY_HEALTH, and this handoff to distinguish the `main` baseline (`1ab4245`) from the local integration. Task 4 commit `4bc4b48` adds recorded lost-satellite visibility, launch/salvage feedback, and per-record recovery attribution without changing the D-125 degradation/drift placeholders. Task 4 exact local validation is recorded in section 3.7. `docs/BROWSER_PREVIEW.md` still correctly says Pages is manual and approval-gated.

---

## 15. Exact next steps

### 15.1 For the owner's CLI + subagent setup on an Ubuntu VM

1. Fetch the repository and inspect local branch state before work. `main` baseline is `1ab4245`; Task 1/2 integration and Task 4 are on pushed branch `feature/repeatable-prototype-loop` (Task 4 code commit `4bc4b48`, with docs follow-ups on top).
2. Install the toolchain (section 7): Qt 6.8.3 desktop, CMake, Ninja, g++ (C++20), Python 3; optionally Emscripten 3.1.56 and Qt `wasm_singlethread` for browser builds.
3. Re-run the exact combined checks in section 3.4 if the local tree or toolchain changes. Do not treat a headless startup as browser interaction validation.
4. Keep future parallel work in disjoint file areas and separate build directories; read each report before integrating shared files.
5. Real visual UI and Chromebook/device interaction checks remain owner-side work. Pages remains manual and approval-gated.

### 15.2 Next coding and design work (in priority order)

1. **Owner review:** decide whether the nine-object/65 kg prototype salvage scenario is acceptable as temporary engineering content. All object yields, component quality/condition/mass, crossing orbits, and totals are explicitly provisional D-125 placeholders.
2. **Owner brainstorm (design, no dependent code until answered):** Achievements/Easter eggs content, final balance, and base power/upkeep/failure rules. Preserve the D-125 labels and ask before replacing values with final ones.
3. **Milestone E — manual plotting/navigation:** manual waypoint plotting and route recommendations remain blocked on owner decisions about cursor/waypoint-to-orbital-state mapping and route generation. Do not guess the mapping.
4. **Lost-satellite recovery UX and correctness:** station orbit/age visibility, launch feedback, salvage labels, and originating-record completion attribution are implemented and tested. New recovery mechanics remain blocked on owner decisions listed in DESIGN.md.
5. Continue the broader Milestone D loop using confirmed rules; final balance and risk/recovery decisions remain open. Then proceed to campaign/world building and packaging/browser validation as recorded in `ROADMAP.md`.
6. Task 4 was pushed to `feature/repeatable-prototype-loop`; check the current Actions run on its latest head before any further work. A PR is still needed if the owner wants review against `main`; merge/deploy remains owner-controlled.

### 15.3 Known limits worth a future look (not yet owner decisions)

- Under the provisional 75/25 collision split, frame failure comes before installed components enter warning bands; installed-part warnings are rare in play. Test hooks do exercise all states. Any broader damage source or split change needs the owner's design decision.
- Current salvage content is a nine-object, 65 kg D-125 engineering scenario, not final encounter design or balance. Confirm the placeholder scenario is useful before treating it as a long-lived test fixture.
- Lost-satellite debris is still generated from the existing recorded component/PDU/frame contents and the unchanged D-125 degradation/drift placeholders. Recovery rates, tiers, search grids, part-loss rules, base collisions, and broader recovery UX remain open; do not invent them.
- Final balance, base power/upkeep/failure, Achievements/Easter eggs, and Milestone E route/waypoint mapping remain owner decisions.

## 16. Quick command reference

```sh
# Local git identity used in the chat workspace
git -c user.name="Hugh McAlister" -c user.email="274521025+grepm@users.noreply.github.com" commit ...

# GitHub CLI (token from the project secret; never write the value to a file)
export GH_TOKEN="$grepm_orbit_freebuff"
tools/bin/gh pr list --repo grepm/orbit --state open --limit 10 --json number,title,headRefName,mergeable,mergeStateStatus
tools/bin/gh run list --repo grepm/orbit --branch main --limit 6 --json databaseId,headSha,status,conclusion,name,event,workflowName
tools/bin/gh run view <run-id> --repo grepm/orbit --json status,conclusion,jobs
tools/bin/gh pr merge <number> --repo grepm/orbit --merge --delete-branch=false   # only when authorised

# Native tests in the sandbox build
export LD_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu
/tmp/qtvenv/bin/cmake --build /tmp/orbit_build --parallel 2
cd /tmp/orbit_build && /tmp/qtvenv/bin/ctest --output-on-failure

# Offscreen smoke test (exit 124 after 5 s is expected)
timeout 5s env QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  LD_LIBRARY_PATH=/tmp/sysroot/usr/lib/x86_64-linux-gnu \
  /tmp/orbit_build/orbit-janitor -platform offscreen

# WebAssembly build
source /tmp/emsdk/emsdk_env.sh; export PATH=/tmp/qtvenv/bin:$PATH
/tmp/qtvenv/bin/cmake --build /tmp/orbit_build_wasm --parallel 2

# Python helper tests
python3 -m unittest discover -s scripts -p 'test_*.py'
```

---

## 17. Document map

| File | Role | Status |
|---|---|---|
| `DESIGN.md` | Authoritative gameplay specification and decision register D-001 to D-132 | Current; authoritative |
| `AGENTS.md` | Agent rules, "Active Context & Guardrails", pointer to this file | Current |
| `docs/HANDOFF.md` | This file: working agreements, tooling, exact commands, current state | Current (30 Dec 2026) |
| `README.md` | Player/developer overview, controls, build | Updated 30 Dec for the local combined branch and push/CI limitation |
| `STATUS.md` | Plain-language dashboard | Updated 30 Dec; local checks and remote limitation recorded |
| `ROADMAP.md` | Milestones and provisional values | Updated 30 Dec; baseline, branch, and D-125 scenario current |
| `docs/ARCHITECTURE.md` | Module boundaries, save layer, tests | Updated 30 Dec; combined local validation and unverified items current |
| `docs/DEVELOPMENT_STATUS.md` | Validation history and handoff notes | Updated 30 Dec; no current-branch CI claim |
| `docs/REPOSITORY_HEALTH.md` | Repository and security review plus current local state | Updated 30 Dec; historical review scope distinguished from current branch |
| `docs/BROWSER_PREVIEW.md` | Manual Pages workflow | Current; Pages not enabled |
| `docs/ORBITAL_SIMULATION.md`, `docs/ORBITAL_ELEMENTS.md`, `docs/TRANSFER_PACING.md` | Older core engineering notes | Reference |
