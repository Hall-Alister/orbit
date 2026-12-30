# Repository health and security review

**Date:** 30 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Historical review scope:** repository and security review dated 30 December 2026
**Current local integration:** `feature/repeatable-prototype-loop` (Task 1 `3edf48c`, Task 2 `3417a33`, merge `0c4bf20`)
**Current `main` baseline:** `1ab4245` (PR #30)
**Scope:** repository organisation, documentation accuracy, code security, supply-chain posture, and GitHub Actions.

## How the review was done

- `gh` CLI 2.108.0 was installed locally and authenticated with the project secret `grepm_orbit_freebuff` (fine-grained token for the `grepm` account; repository permissions report admin). Actions, branches, pull requests, workflow files, and repository metadata were read through the GitHub API.
- Two read-only review passes covered the diff since `origin/main`: one for repository standards (`AGENTS.md`, architecture rules, documentation accuracy), one for the specification (`DESIGN.md` D-071 to D-128, `ROADMAP.md`).
- A third read-only pass reviewed both workflows, the save/load path, the campaign parser, QML input, `.gitignore`, and all Git history for common secret patterns.
- Local validation used a real Qt 6.8.3 toolchain (native release build, CTest, Qt Test controller suite, Qt Quick Test suite, offscreen startup smoke test) and the local Qt 6.8.3 WebAssembly build with Emscripten 3.1.56.

## Token permissions that could and could not be checked

- Allowed: reading repository metadata, branches, pull requests, workflow runs, workflow files, and Actions permissions. Reading Actions runs and workflow files worked.
- Not allowed by this fine-grained token: the secret-scanning alerts endpoint returned 403. Secret scanning is enabled on the repository (with push protection); alert status was not read with the token.
- The Dependabot alerts endpoint returned 403 at the initial review; Dependabot alerts and security updates were later enabled with owner permission, as recorded below.
- Code scanning returned 404 during the initial review; CodeQL default setup was subsequently configured and its first analysis passed, as recorded below.

## Issues found and fixed in this pass

| Area | Issue | Fix |
|---|---|---|
| Repository organisation | Old Quickshell prototype files (`BarWidget.qml`, `GameView.qml`, `Panel.qml`, `OrbitModel.js`, `manifest.json`) and stale backups (`DESIGN.md.backup`, `PROTOTYPE_DESIGN.md (deprecated)`) sat in the repository root. | Removed from the current tree (still in Git history); `DESIGN.md` notes this; README has a repository layout section. |
| Documentation | README, STATUS, ROADMAP, architecture, and development status said PR #20 was open and unmerged, said CI was pending, described a 30x coast scale (code uses 120x), and omitted the Milestone C controls and behaviour. | Corrected to the merged-PR history, the current branch state, the 120x coast scale, and the R / M / station-menu controls. |
| Supply chain | Every workflow action was pinned to a moving tag, not a commit SHA, and the Pages workflow used a different checkout version. | All actions pinned to full commit SHAs with the release tag in a comment. `.github/dependabot.yml` added for weekly `github-actions` updates. |
| Workflow permissions | The Pages workflow granted `pages: write` and `id-token: write` to the whole workflow, including the build job that runs repository code and third-party tooling. | Workflow default is `contents: read`; the build job gets `pages: read`; only the deploy job gets `pages: write` and `id-token: write`. |
| CI server exposure | The headless Chrome smoke tests served the build with `python3 -m http.server` on all interfaces. | Added `--bind 127.0.0.1` to both servers. |
| Save robustness | Saves were written in place (a crash could truncate them), the backup was never used for loading, a load failure was reported as success, and there was no file-size limit. | Atomic `QSaveFile` writes for save and backup, a 1 MiB size cap, backup fallback on load, and accurate load messages. Manual save is refused during an active expedition so the last station save stays the recovery point. |
| Save parser | `PDU` accepted values other than 0/1, `ACTIVE` did not check parse failure, and a lost-satellite record accepted a negative loss time. | Parser now rejects these; tests added in `test_base_campaign.cpp`. Controller tests added for backup fallback, no-save startup, and refused in-flight save. |
| Keyboard mismatch | The station menu message says "M CLOSES AT THE MAIN MENU", but the keyboard handler ignored M while docked. | Docked M now calls `toggleStationMenu()`, matching the Escape/Backspace back behaviour; QML keyboard test added. |
| `.gitignore` | Local helper binaries, logs, and env files were not ignored. | Added `/tools/`, `*.log`, `.env`, `.env.*`. |

## Repository settings applied with owner permission (30 December 2026)

- Dependabot alerts enabled; no open alerts. Dependabot security updates enabled.
- CodeQL default setup configured for C/C++, Python, and Actions (default query suite, weekly schedule). First analysis run passed with 0 code-scanning alerts.
- Required action SHA pinning enabled (`sha_pinning_required: true`); all workflow actions are pinned to full commit SHAs.
- `main` branch protection: added after the menu-fix pull request merge, requiring a pull request and the passing `Linux / Qt 6.8` and `Browser / Qt 6.8 WebAssembly` checks.

## Remaining recommendation

- Confirm secret-scanning alerts are empty in the Security tab (the token could not read them; secret scanning and push protection are enabled).

## Current branch and merge state

- `main` is at `1ab4245` (PR #30), after PR #21, PRs #26–#28, Dependabot PRs #22–#25, and the Pages hidden-file fix.
- Task 1 branch `feature/component-condition-panel` is at `3edf48c`; Task 2 branch `feature/repeatable-prototype-loop` is at `3417a33` and contains Task 1 through local merge `0c4bf20`.
- The two task branches and their merge are unpushed because GitHub writes return 403 in this workspace. GitHub Actions has not run on these local commits. Older Actions results below refer to their exact historical SHAs only.
- The combined local branch passed native Qt 6.8.3 build, 26/26 CTest, the five-second offscreen startup check (expected exit 124, no QML warnings), a fresh WebAssembly build with five runtime files, and 5 Python helper tests. It was not visually inspected; no real-device browser check was run.
- No public deployment was performed; Pages remains manual and approval-gated.

## Design and specification gaps found (for owner decision)

These came from the read-only spec review against `DESIGN.md`. They are gameplay or interface decisions, not security defects, and were not silently changed.

1. **Top bar and menu order (D-088, D-123) — fixed on `feature/milestone-c-menu-fixes`:** the top bar now has a SETTINGS placeholder button (available at the station; refused with a message in flight), and the main station menu order is Hangar, Construction shop, Achievements, Easter eggs, Launch, then Base Storage / Cargo Transfer, Save, New Run, and Quit.
2. **Docking panel (D-122) — fixed on `feature/milestone-c-menu-fixes`:** automatic docking now opens the Base Storage / Cargo Transfer panel; Back returns to the main station menu.
3. **Quit during an expedition (section 9.4) — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-132):** quitting during an active flight, including closing the window, marks the active satellite as lost debris and saves that before exit; the next start resumes at the station without it. A manual save during flight is still refused. Quitting from the station does not lose a satellite.
4. **Collision damage scope — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-129):** one collision splits its damage: the frame takes 75% (the scrap-mix multiplier applies to the frame share only) and installed parts take 25% in total, split equally across the eight slot parts and the fixed PDU. Installed parts can now be damaged and destroyed, and emergency repair on slot parts is reachable in play. Balance note: under the provisional 75/25 shares the frame reaches 0% long before installed parts reach the warning bands, so part destruction and the all-components rule rarely occur from collisions alone.
5. **Failure conditions (section 9.1) — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-130):** condition warnings at 80%, 50%, and 30% for the frame and each installed part separately; the satellite is lost when all eight slots and the PDU are below 10% condition (destroyed parts and empty slots count; the frame is excluded and keeps its 0% rule), checked continuously while flying after any condition change. Launch is not refused; the satellite is lost in flight when the check runs.
6. **Provisional rules — confirmed (D-131):** New Run starter stock, the "cannot dismantle the last satellite" guard, and the PDU launch requirement are confirmed as implemented. The fixed PDU is station-repair only (no emergency in-flight repair); a destroyed PDU is replaced with a built spare.
7. **Controller rule duplication — fixed on `feature/core-rules-and-controller-tests`:** shop recipe details now come from the core recipe functions, and the station repair menu uses `BaseCampaign` repair quotes (`quoteFrameRepair`, `quotePduRepair`, `quoteSlotRepair`) instead of repeating cost, gain, materials, and stock logic. Dead `ComponentDefinition` fields and unused helpers (`findComponentDefinitionForFamily`, `SalvageField::findEntry`) were removed.

## Verified checks

Combined local verification on 30 December 2026, branch `feature/repeatable-prototype-loop` at merge `0c4bf20`:

- Native Qt 6.8.3 configure/build passed.
- Full CTest passed 26/26, including the controller and QML suites.
- Five-second offscreen/software startup ended with expected timeout exit 124 and no QML warnings.
- Fresh Qt 6.8.3 WebAssembly build with Emscripten 3.1.56 passed; HTML, JS, WASM, `qtloader.js`, and `qtlogo.svg` were all present and non-empty.
- Python helper tests passed 5/5.
- GitHub Actions was not run on this unpushed head. Visual UI inspection, local headless Chrome interaction, and real Chromebook/device input were not verified.

Historical CI runs earlier in this document apply only to the SHAs named in those entries; they do not validate the local task branches.
