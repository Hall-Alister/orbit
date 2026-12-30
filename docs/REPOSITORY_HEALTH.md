# Repository health and security review

**Date:** 30 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Branch reviewed:** `feature/milestone-b-salvage`  
**Scope:** repository organisation, documentation accuracy, code security, supply-chain posture, and GitHub Actions.

## How the review was done

- `gh` CLI 2.108.0 was installed locally and authenticated with the project secret `grepm_orbit_freebuff` (fine-grained token for the `grepm` account; repository permissions report admin). Actions, branches, pull requests, workflow files, and repository metadata were read through the GitHub API.
- Two read-only review passes covered the diff since `origin/main`: one for repository standards (`AGENTS.md`, architecture rules, documentation accuracy), one for the specification (`DESIGN.md` D-071 to D-128, `ROADMAP.md`).
- A third read-only pass reviewed both workflows, the save/load path, the campaign parser, QML input, `.gitignore`, and all Git history for common secret patterns.
- Local validation used a real Qt 6.8.3 toolchain (native release build, CTest, Qt Test controller suite, Qt Quick Test suite, offscreen startup smoke test) and the local Qt 6.8.3 WebAssembly build with Emscripten 3.1.56.

## Token permissions that could and could not be checked

- Allowed: reading repository metadata, branches, pull requests, workflow runs, workflow files, and Actions permissions. Reading Actions runs and workflow files worked.
- Not allowed by this fine-grained token: the secret-scanning alerts endpoint returned 403. Secret scanning is enabled on the repository (with push protection); alert status was not read with the token.
- Dependabot alerts returned 403 because Dependabot alerts are disabled on the repository.
- Code scanning (CodeQL) returned 404 because no analysis has been uploaded yet.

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

## Open branch and merge state

- PR #21 merged `feature/milestone-b-salvage` into `main` at `3d4db3a` on 30 December 2026. `main` now contains Milestone B and the Milestone C slice; Build and test passed on the merge commit.
- PR #26 merged `feature/milestone-c-menu-fixes` into `main` at `673fffa` on 30 December 2026; the D-122 and D-123 fixes and their tests are on `main`.
- PR #27 merged `feature/core-rules-and-controller-tests` into `main` at `49b824d` on 30 December 2026; the core rule deduplication, controller test hooks, new controller tests, and dead-field cleanup are on `main`.
- Branch `feature/collision-warnings-and-loss-rule` carries the D-129 to D-132 implementation (split collision damage, condition warnings and all-components failure rule, station-only PDU repair, quit-during-flight loss) and its tests. Local checks: 26 of 26 CTest tests, 33 controller test cases, 11 QML tests, offscreen smoke OK, local WebAssembly build OK. CI on the pushed head is checked after the push.
- Old merged feature branches remain on the remote; deleting branches is a destructive action and was not done.

## Design and specification gaps found (for owner decision)

These came from the read-only spec review against `DESIGN.md`. They are gameplay or interface decisions, not security defects, and were not silently changed.

1. **Top bar and menu order (D-088, D-123) — fixed on `feature/milestone-c-menu-fixes`:** the top bar now has a SETTINGS placeholder button (available at the station; refused with a message in flight), and the main station menu order is Hangar, Construction shop, Achievements, Easter eggs, Launch, then Base Storage / Cargo Transfer, Save, New Run, and Quit.
2. **Docking panel (D-122) — fixed on `feature/milestone-c-menu-fixes`:** automatic docking now opens the Base Storage / Cargo Transfer panel; Back returns to the main station menu.
3. **Quit during an expedition (section 9.4) — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-132):** quitting during an active flight, including closing the window, marks the active satellite as lost debris and saves that before exit; the next start resumes at the station without it. A manual save during flight is still refused. Quitting from the station does not lose a satellite.
4. **Collision damage scope — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-129):** one collision splits its damage: the frame takes 75% (the scrap-mix multiplier applies to the frame share only) and installed parts take 25% in total, split equally across the eight slot parts and the fixed PDU. Installed parts can now be damaged and destroyed, and emergency repair on slot parts is reachable in play. Balance note: under the provisional 75/25 shares the frame reaches 0% long before installed parts reach the warning bands, so part destruction and the all-components rule rarely occur from collisions alone.
5. **Failure conditions (section 9.1) — answered and implemented on `feature/collision-warnings-and-loss-rule` (D-130):** condition warnings at 80%, 50%, and 30% for the frame and each installed part separately; the satellite is lost when all eight slots and the PDU are below 10% condition (destroyed parts and empty slots count; the frame is excluded and keeps its 0% rule), checked continuously while flying after any condition change. Launch is not refused; the satellite is lost in flight when the check runs.
6. **Provisional rules — confirmed (D-131):** New Run starter stock, the "cannot dismantle the last satellite" guard, and the PDU launch requirement are confirmed as implemented. The fixed PDU is station-repair only (no emergency in-flight repair); a destroyed PDU is replaced with a built spare.
7. **Controller rule duplication — fixed on `feature/core-rules-and-controller-tests`:** shop recipe details now come from the core recipe functions, and the station repair menu uses `BaseCampaign` repair quotes (`quoteFrameRepair`, `quotePduRepair`, `quoteSlotRepair`) instead of repeating cost, gain, materials, and stock logic. Dead `ComponentDefinition` fields and unused helpers (`findComponentDefinitionForFamily`, `SalvageField::findEntry`) were removed.

## Verified checks in this pass

- Branch `feature/collision-warnings-and-loss-rule` (30 December 2026): native build OK; `ctest` passed 26 of 26 tests, including 33 controller test cases in `orbit_app_tests` and 11 QML tests in `orbit_qml_tests`; the offscreen startup smoke test stayed up for its 5-second window with only the Fontconfig warning; the local WebAssembly build succeeded. New tests cover the 75/25 collision split, per-part condition warnings, the all-parts-below-10% loss rule, launch with failing parts, station-only PDU repair, and quit-during-flight loss.
- Local native build with Qt 6.8.3: success.
- `ctest` on `feature/core-rules-and-controller-tests`: 26 of 26 tests passed, including 28 controller test cases in `orbit_app_tests` and 11 QML tests in `orbit_qml_tests`. New controller tests cover collision frame wear and contact latching, the lost-satellite transition, and base power drain and warning. `test_base_campaign` also checks that repair quotes match the repair actions.
- Offscreen startup smoke test: the application stayed up for the 5-second window with no QML errors (only a Fontconfig warning because no font configuration file exists in the sandbox).
- Python CI helper tests: 5 tests passed.
- Local WebAssembly build: success (all five runtime files present).
- GitHub Actions run [52651306542](https://github.com/grepm/orbit/actions/runs/52651306542) passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly on `b9a50f6`; run [52654604641](https://github.com/grepm/orbit/actions/runs/52654604641) passed both jobs on the PR #21 merge `3d4db3a`; run [52656077052](https://github.com/grepm/orbit/actions/runs/52656077052) passed both jobs on `ab13929` for the menu and docking fixes (27 controller tests locally).
- Not verified: visual inspection of the UI, headless Chrome browser checks locally, real Chromebook/device input, and the GitHub settings that need owner action.
