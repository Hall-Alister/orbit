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
- `feature/core-rules-and-controller-tests` carries the core rule deduplication, controller test hooks, the new controller tests, and dead-field cleanup.
- Old merged feature branches remain on the remote; deleting branches is a destructive action and was not done.

## Design and specification gaps found (for owner decision)

These came from the read-only spec review against `DESIGN.md`. They are gameplay or interface decisions, not security defects, and were not silently changed.

1. **Top bar and menu order (D-088, D-123) — fixed on `feature/milestone-c-menu-fixes`:** the top bar now has a SETTINGS placeholder button (available at the station; refused with a message in flight), and the main station menu order is Hangar, Construction shop, Achievements, Easter eggs, Launch, then Base Storage / Cargo Transfer, Save, New Run, and Quit.
2. **Docking panel (D-122) — fixed on `feature/milestone-c-menu-fixes`:** automatic docking now opens the Base Storage / Cargo Transfer panel; Back returns to the main station menu.
3. **Quit during an expedition (section 9.4) — handled by the in-flight save refusal:** quitting never writes a save, and manual save during flight is refused, so the last valid station save remains the recovery point and the pre-launch state is restored on the next start. A separate lost-satellite record is not written on quit. Asked back to the owner on 30 December 2026: keep this rollback reading, or mark the active satellite lost in that save.
4. **Collision damage scope:** only the frame takes collision damage, so emergency repair, part destruction, and spare-PDU replacement cannot be reached in normal play yet. **Owner answer, 30 December 2026: fixed share (D-129).** Not implemented yet; the share size, the split across installed parts, and the scrap-mix multiplier scope are asked back.
5. **Failure conditions (section 9.1):** "all installed components below 10% condition" is not checked; fuel exhaustion only stops thrust. **Owner answer, 30 December 2026: condition warnings at 80%, 50%, and 30%, and satellite loss as the outcome (D-130).** Not implemented yet; the condition the warnings track, the component set for the loss check, the check timing, and whether launch is refused are asked back.
6. **Provisional rules not in the D-125 list:** New Run starter stock, the "cannot dismantle the last satellite" guard, repairing a surviving PDU, and requiring the PDU for launch are implemented provisionally and recorded in the change log. Sent to the owner for confirmation on 30 December 2026.
7. **Controller rule duplication — fixed on `feature/core-rules-and-controller-tests`:** shop recipe details now come from the core recipe functions, and the station repair menu uses `BaseCampaign` repair quotes (`quoteFrameRepair`, `quotePduRepair`, `quoteSlotRepair`) instead of repeating cost, gain, materials, and stock logic. Dead `ComponentDefinition` fields and unused helpers (`findComponentDefinitionForFamily`, `SalvageField::findEntry`) were removed.

## Verified checks in this pass

- Local native build with Qt 6.8.3: success.
- `ctest` on `feature/core-rules-and-controller-tests`: 26 of 26 tests passed, including 28 controller test cases in `orbit_app_tests` and 11 QML tests in `orbit_qml_tests`. New controller tests cover collision frame wear and contact latching, the lost-satellite transition, and base power drain and warning. `test_base_campaign` also checks that repair quotes match the repair actions.
- Offscreen startup smoke test: the application stayed up for the 5-second window with no QML errors (only a Fontconfig warning because no font configuration file exists in the sandbox).
- Python CI helper tests: 5 tests passed.
- Local WebAssembly build: success (all five runtime files present).
- GitHub Actions run [52651306542](https://github.com/grepm/orbit/actions/runs/52651306542) passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly on `b9a50f6`; run [52654604641](https://github.com/grepm/orbit/actions/runs/52654604641) passed both jobs on the PR #21 merge `3d4db3a`; run [52656077052](https://github.com/grepm/orbit/actions/runs/52656077052) passed both jobs on `ab13929` for the menu and docking fixes (27 controller tests locally).
- Not verified: visual inspection of the UI, headless Chrome browser checks locally, real Chromebook/device input, and the GitHub settings that need owner action.
