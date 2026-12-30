# Browser preview deployment

**Status:** Desired delivery target for now; workflow prepared, not published.  
**Deployment trigger:** Manual `workflow_dispatch` only.  
**Target:** GitHub Pages.

## Why the browser build matters

Browser gameplay is a desired delivery outcome for now because the project owner does not have an Arch Linux environment for testing. The standalone Linux desktop remains the primary product and Arch/AUR remains the intended distribution target. The browser build uses the same Qt Quick interface and C++ core compiled to WebAssembly.

## What this publishes

The workflow builds the existing Qt Quick application for Qt 6.8 single-threaded WebAssembly and stages the five runtime files required by the generated HTML page:

- `orbit-janitor.html`
- `orbit-janitor.js`
- `orbit-janitor.wasm`
- `qtloader.js`
- `qtlogo.svg`

It also adds `.nojekyll` and uploads only the staged runtime directory. It does not publish build-system files or native binaries.

The preview contains the current playable flight and salvage prototype with clearly labelled placeholder values. It is **not yet the complete game**.

## Test the CI artifact locally

The latest WebAssembly build is attached to the newest successful `Build and test` run on the `feature/milestone-b-salvage` branch as the `orbit-janitor-webassembly` artifact. Open the run in the repository's Actions tab, or use the run link in [STATUS.md](../STATUS.md).

1. Open the run in the repository's **Actions** tab and download `orbit-janitor-webassembly`.
2. Unpack the ZIP file.
3. From the unpacked folder, run `python3 -m http.server 8000`.
4. Open `http://localhost:8000/orbit-janitor.html` in Chrome.

This serves the same five runtime files that the Pages workflow publishes. It does not require public hosting.

## Publishing is deliberately manual

This workflow does not run on pushes, pull requests, or merges. It only runs when someone manually dispatches it from the repository's default branch.

Before its first use, the repository owner must enable GitHub Pages and select **GitHub Actions** as the deployment source in the repository's Pages settings.

After the workflow is on the default branch and Pages has been enabled:

1. Open the repository's **Actions** tab.
2. Select **Deploy browser preview**.
3. Use **Run workflow** on the default branch.
4. Wait for the build and deployment jobs to succeed.
5. Open the Pages URL shown on the deployment job.

A successful manual run makes the technical preview publicly accessible. Do not run it until public hosting has been explicitly approved.

## Validation boundary

The workflow verifies all five runtime files before upload. The CI workflow separately performs a headless Chrome startup smoke test. Neither check replaces interactive testing on the target Chromebook, especially keyboard focus, rendering, resizing, and background-tab timing.
