# Agent instructions

These instructions apply to the entire repository. More specific `AGENTS.md` files in subdirectories may add constraints, but must not weaken the project-wide design and safety rules below.

## Project

Orbit Janitor is a keyboard-first, 2D orbital salvage and maintenance game. The primary product is a standalone Linux desktop application; a playable browser build is also a current delivery goal so the project owner can test on a Chromebook. The browser build must reuse the same Qt Quick/C++ application, not become a separate JavaScript game.

Repository: https://github.com/grepm/orbit

Before making changes, inspect the current repository state and read:
- [`docs/HANDOFF.md`](docs/HANDOFF.md) — **mandatory first read for any agent (Freebuff CLI, Codex, or a subagent) before writing code.** It holds working agreements, exact Ubuntu/CI commands, GitHub access, code and test conventions, current implementation state, known limits, open questions, and next steps.
- [`DESIGN.md`](DESIGN.md) — canonical gameplay design and decision record.
- [`README.md`](README.md) — project overview, build instructions, and current limitations.
- [`STATUS.md`](STATUS.md) — plain-language project status.
- [`ROADMAP.md`](ROADMAP.md) — delivery milestones and exit criteria.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — technical boundaries and implementation details.
- [`docs/DEVELOPMENT_STATUS.md`](docs/DEVELOPMENT_STATUS.md) — implementation handoff and validation status.

These documents can become stale. Verify claims against the code, current Git history, and current CI before relying on them.

## Active Context & Guardrails

This is a concise summary. The full detail is in [`docs/HANDOFF.md`](docs/HANDOFF.md); read it before writing code.

- **State:** Milestone A, Milestone B, and the first Milestone C slice are merged into `main` through PR #21, #26, #27, and #28 (`main` at `abfaf23`, 30 December 2026: D-129 to D-132 implemented). All gameplay values in the current build are provisional placeholders (D-125), not final balance.
- **Platforms:** standalone Linux desktop is primary; Arch/AUR is the intended distribution target; Omarchy/Quickshell stay optional. Browser gameplay (same Qt Quick/C++ app compiled to WebAssembly) is a desired delivery outcome for now because the owner has no Arch Linux for testing; it must never become a separate JavaScript game.
- **Boundaries:** `src/core/` is authoritative, Qt-free, file-I/O-free, and owns rules once (recipe text and repair quotes come from core functions; the controller must not repeat them). `SimulationController` wires core to QML. QML is presentation and keyboard input only; no physics or duplicated game rules.
- **Design authority:** `DESIGN.md` wins on gameplay. If a required rule or value is unresolved, stop before the dependent code, explain the ambiguity, give the smallest set of alternatives, and ask the owner in one consolidated check-in. Continue independent work. Never turn a placeholder or convenience into a permanent rule. Do not invent final balance, recipes, failure thresholds, narrative, or save-format rules.
- **Validation:** never continue past a failed local test, build, or GitHub Actions check. Stop, tell the owner exactly what failed, fix the cause, and re-run. Check CI on every pushed head; a green run on an older commit does not cover a new head. Report only verified results and state what is unverified. Headless Chrome startup is not proof of playable browser interaction; real Chromebook/device testing has not been done.
- **Git and release safety:** commit coherent batches only when asked; work on a short-lived feature branch and open a PR to `main`; merge with `gh pr merge --merge --delete-branch=false` only with explicit owner approval for that merge and green CI on the head; check `main` Build and test and CodeQL after a merge. Never force-push, delete branches, discard existing work, change repository settings, deploy, or publish without explicit owner approval. The manual Pages workflow stays manual and approval-gated.
- **Tooling and secrets:** the GitHub token lives only in the project secret `grepm_orbit_freebuff` (used as `GH_TOKEN` in the shell) and must never appear in a file, commit, command, or chat. The local `gh` binary is untracked at `tools/bin/gh`. Local Ubuntu/WebAssembly toolchain recipes and CI polling commands are in `docs/HANDOFF.md` sections 7 and 8.
- **Conventions:** `QT_NO_KEYWORDS` is set globally (core member `slots`); use `Q_SIGNALS`, `Q_SLOTS`, `Q_EMIT`. Test hooks are compiled only under `ORBIT_ENABLE_TEST_HOOKS` for `orbit_app_tests` and are named `...ForTest`; use `prepareQuitForTest` instead of `QCoreApplication::quit()` in tests. Save-layer rules, naming conventions, and the docs to update are in `docs/HANDOFF.md` section 9.
- **Multi-agent work:** when using subagents (for example on an Ubuntu VM), give each a disjoint file area, a clear brief, and read every report before editing shared files. The Herdr debate workflow below may be unavailable; never pretend it ran. The owner wants large vertical playable slices, coherent commits, one consolidated design check-in, and plain factual reports (completed, playable now, remaining, next, decisions needed, verified/unverified).

## Authority and design decisions

1. `DESIGN.md` is authoritative for gameplay decisions. Direct, explicit project-owner decisions recorded there take precedence over suggestions, assumptions, old summaries, and convenient implementation choices.
2. Preserve the document's decision labels: **CONFIRMED**, **CONFIRMED DIRECTION / DETAILS OPEN**, **PROPOSED ONLY**, **UNRESOLVED**, and **REJECTED / NOT THE INTENDED DESIGN**.
3. A confirmed feature direction does not authorise inventing its detailed rules, numbers, balance, narrative, or interface behaviour.
4. **If a required design decision is unclear, stop before implementing the dependent behaviour and ask the project owner.** Explain the exact ambiguity, why it affects implementation, and the smallest useful set of alternatives. Do not guess, silently choose a default, or disguise a design choice as a technical necessity.
5. Continue independent work that does not depend on the unresolved decision. You may use temporary technical placeholders only when genuinely necessary; label them clearly, isolate them, document their provisional nature, and make them straightforward to replace. Never present placeholder values or prototype behaviour as final game design.
6. Do not silently change the game's premise, tone, controls, platform priorities, or confirmed mechanics.

## Architecture and technology

The approved implementation direction is:
- Qt 6.8 or newer, Qt Quick/QML, and C++20.
- CMake build system.
- C++ core owns authoritative simulation and gameplay state and should remain independent of Qt and platform APIs where practical.
- QML owns presentation and input. It must not become the authoritative physics or gameplay implementation.
- Linux desktop and WebAssembly should build from the same application and core.
- Keep the game standalone. Omarchy, Quickshell, and other desktop integrations are optional and must not become runtime requirements.

Preserve existing architecture and reuse working systems. Do not introduce a new engine, frontend, framework, or parallel simulation merely because it is fashionable. Propose a significant architecture change with evidence and obtain project-owner approval before committing to it.

The current foundation includes fixed-step orbital simulation, orbital diagnostics, a runtime coordinator, caller-configured propulsion and fuel, continuous caller-authored transfer execution, prototype navigation, component inventory/assembly, and a Qt Quick preview. Consult the code and architecture document for exact current behaviour. Do not mistake prototypes or engineering placeholders for completed gameplay.

## Multi-agent debate and actions

Use Herdr's multi-agent workflow for substantive design, architecture, or implementation proposals when the required agents and CLI are available.

- **Partner agent:** if you are `architect`, your partner is `critic`; if you are `critic`, your partner is `architect`.
- **Send a proposal or counter-argument:**
  ```sh
  herdr agent prompt <partner> "<msg>" --wait
  ```
- **Read the partner's latest unwrapped response:**
  ```sh
  herdr agent read <partner> --source recent-unwrapped --lines 100
  ```
- **Invoke an available workspace plugin action:**
  ```sh
  herdr plugin action invoke <plugin.action_id>
  ```
- **Debate limit:** complete no more than three rounds. A round consists of one proposal/counter-argument exchange and review of the partner's response. Do not continue debating indefinitely.
- **Before editing files:** stop the debate after at most three rounds and write a concise summary of the proposal, strongest objections, resolved disagreements, remaining uncertainty, and consensus. Only then begin implementation.
- **No false consensus:** if the agents still disagree after three rounds, record the disagreement and ask the project owner when it affects design, architecture, scope, or another owner-controlled decision. Do not resolve a gameplay ambiguity by majority vote.
- **Unavailable tools:** if Herdr, either partner agent, or a required plugin action is unavailable, do not pretend it ran. State the limitation and proceed only with independent work that does not require the missing capability.
- **Owner authority:** agent consensus is advisory. It cannot override `DESIGN.md`, project-owner decisions, security requirements, or the approval gates elsewhere in this file.

## Implementation approach

- Work toward the next meaningful **vertical gameplay milestone**, using the exit criteria in `ROADMAP.md`. Avoid stopping after isolated classes, disconnected abstractions, or a successful compile when the milestone remains incomplete.
- Prefer a small, coherent, playable end-to-end slice over broad but unintegrated systems.
- Break large milestones into internal tasks and complete the independent work without asking the owner to repeatedly issue “continue” commands.
- Add or update automated tests alongside each meaningful behaviour change.
- Keep Linux and WebAssembly builds working. Test the actual behaviour that changed, not just compilation.
- Update documentation when implementation, commands, limitations, or validation status change. Never claim a feature, test, CI run, merge, or deployment succeeded unless verified.
- Keep changes reviewable and commits coherent. Avoid unnecessary tiny commits and avoid bundling unrelated changes.
- Report progress in plain language: what changed, what was tested, what remains, and any genuine decision needed.

## Simulation and gameplay constraints

- Preserve continuous orbital motion and physically simulated transfers. Do not teleport the satellite or directly assign a new orbit to fake a manoeuvre.
- Keep the simulation fixed-step; physics must not depend directly on display refresh.
- Keep simulation updates separate from rendering. QML should display state produced by the C++ core.
- Do not invent final thrust curves, fuel rates/capacities, component performance, slots, compatibility, cargo capacity, capture probabilities, collision/damage rules, route geometry, waypoint mapping, base power/failure thresholds, or save-format rules. Follow `DESIGN.md` and ask when a required detail remains open.
- Preserve keyboard-only operation for all core interactions.
- Keep the flight computer's established dry, irritated, technically capable personality. Do not make it a cheerful generic assistant.

## Build and validation

Use the repository's current documented commands and workflow. The baseline native commands are:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/orbit-janitor
```

Requirements:
- Check the current CI workflows and use their supported Qt/Emscripten versions and build configuration.
- Run relevant targeted tests, then the full native test suite where practical.
- Validate the WebAssembly build when changing shared application, QML, or core code.
- A headless Chrome startup check proves startup/render-host creation only. It does **not** prove playable browser interaction, keyboard behaviour, sustained rendering, storage, or background-tab timing. State exactly what was verified.
- Do not claim Chromebook/device testing unless it was actually performed on a real device.
- If a local dependency or platform is unavailable, report the limitation and use CI or another supported validation path where possible.
- **Never continue on a failed test or check.** If any local test, build, or GitHub Actions check fails, stop new feature work and tell the project owner at once. State which check failed and the exact error. Fix the cause within scope, then re-run that check. Do not commit, push, or start the next task while a check is failing, and do not assume a fix worked until the check passes again.
- **Check GitHub Actions on the pushed head.** After every push, read the latest workflow run for that commit. A green run on an earlier commit does not cover a new head. If the latest run failed, tell the project owner and stop. If you cannot read the CI result, say so plainly and do not treat the pushed head as validated.

## Current documentation

Use current upstream documentation when relying on framework or tool behaviour. The project minimum is Qt 6.8; prefer the matching Qt 6.8 documentation unless the project deliberately upgrades its baseline.

- Qt 6.8 documentation: https://doc.qt.io/qt-6.8/
- Qt Quick: https://doc.qt.io/qt-6.8/qtquick-index.html
- QML/CMake integration: https://doc.qt.io/qt-6.8/qtqml-cmake-integration.html
- Qt Quick Test: https://doc.qt.io/qt-6.8/qtquicktest-index.html
- Qt for WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- CMake documentation: https://cmake.org/cmake/help/latest/
- C++ reference: https://en.cppreference.com/w/

Check the current documentation for the exact API/version in use rather than relying on memory. Do not upgrade dependencies or the project's minimum versions without a reason, compatibility checks, and project-owner approval where the change affects the supported platform baseline.

## GitHub and release safety

- Work in the current repository and verify the target branch, working tree, open pull requests, and latest CI before making assumptions about project state.
- Do not overwrite or discard existing work. Do not force-push, delete branches, rewrite history, or perform destructive Git operations without explicit approval.
- Do not merge pull requests, change repository settings, publish releases, enable or dispatch public deployment workflows, or deploy the browser game without explicit project-owner approval.
- Keep public browser publishing manual and approval-gated.
- Never commit credentials, tokens, private keys, personal data, or machine-specific secrets. Do not weaken CI or tests just to obtain a green result.
- If a check fails, investigate and fix the cause where it is within scope. Do not hide, skip, or relabel a failing check as a pass.
- Check the latest GitHub Actions result for the pushed head before starting new work and before reporting completion. Report failed runs to the project owner immediately. Never describe the branch as validated when CI on the head failed or was not checked.
- Do not continue on top of failing GitHub Actions runs, even when a local build or test passes.

## When to ask the project owner

Stop and ask before proceeding when:
- A required gameplay or narrative decision is unresolved in `DESIGN.md`.
- A proposed change conflicts with a confirmed design decision.
- A major architecture, engine, platform, dependency-baseline, or product-direction change is needed.
- A destructive Git action, merge, public deployment, or repository-level setting change is required.
- An external blocker or missing permission prevents safe completion.

Do not ask for approval on routine implementation details that are already determined by the design and architecture. Do not interrupt for minor choices that can be made safely within established conventions.

## Definition of done

A milestone is not done merely because code exists or builds. Before reporting completion:
1. The intended behaviour is integrated into the actual application.
2. Relevant automated tests cover success paths, failure paths, and important edge cases.
3. Native and WebAssembly validation has been run when applicable, with results accurately reported.
4. The UI and keyboard flow expose the feature in a usable way.
5. Documentation reflects the actual implementation and its remaining limitations.
6. No unresolved design choice has been silently converted into a requirement.
7. The work is committed or presented as a reviewable change, without merging or deploying unless explicitly authorised.
8. GitHub Actions on the pushed head has passed. If it failed, work stopped and the project owner was told. If the result could not be read, the report says so plainly.

When blocked by a design decision, report the independent work completed and ask only the consolidated question(s) necessary to unblock the next dependent step.
