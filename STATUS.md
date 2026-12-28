# Orbit Janitor: current project status

**Last updated:** 28 December 2026  
**Repository:** https://github.com/grepm/orbit  
**Canonical design:** [DESIGN.md](DESIGN.md)  
**Architecture:** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)

This is the plain-language project dashboard. Update it whenever a meaningful implementation or validation milestone changes what exists or what happens next.

## Where the project is now

Orbit Janitor has a working technical foundation, not yet a playable salvage game.

The current application is a Qt Quick window with a live Earth-centred orbital preview. A small satellite moves along a simulated orbit. The simulation is written in C++ and runs independently of the user interface. QML displays the state and provides the preview controls.

The same application builds for Qt WebAssembly. Headless Chrome has successfully started it in GitHub Actions, confirming that Qt completes its browser-side startup and creates its rendering host. This is not yet proof that all controls, graphics, timing, or storage work on a Chromebook.

## What exists

- **Simulation clock:** bounded fixed-step scheduling, with a default 120 Hz simulation rate.
- **Orbital dynamics:** two-dimensional Earth-centred gravity and caller-supplied thrust acceleration, integrated with velocity-Verlet.
- **Orbital diagnostics:** specific energy, angular momentum, eccentricity, periapsis, apoapsis, and orbital period where the orbit is bound.
- **Runtime coordinator:** connects the fixed-step clock to the orbital simulation and safely faults if integration fails.
- **Transfer pacing primitive:** maps a physical duration to a configurable real-time duration capped at 120 seconds. It does not yet calculate or execute transfers.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, and applies the result to the runtime. The caller still supplies acceleration magnitude; keyboard mapping, fuel use, mass conversion, and repeat timing remain unimplemented.
- **Component state model:** records the confirmed component families and keeps rarity, inherent quality, condition, and physical mass separate. Validation does not define rarity tiers, slots, recipes, or balance values.
- **Component inventory:** stores individual component instances, supports adding/removing them, and tracks aggregate physical mass. There is no arbitrary capacity or slot rule.
- **Satellite assembly:** owns installed component instances, supports install/uninstall and transfers to/from loose inventory, counts component families, and derives installed component mass. Failed transfers preserve both owners. It does not define slots, compatibility, recipes, or performance bonuses.
- **Qt application adapter:** deploy, pause, resume, and stow controls plus live telemetry.
- **Qt Quick interface:** dark orbital viewport and telemetry panel.
- **Automated validation:** native Qt build, application startup check, CTest, WebAssembly build/package checks, and headless Chrome startup smoke test.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario. It is not a confirmed campaign starting orbit.

## Latest validation

- [Run 52284383832](https://github.com/grepm/orbit/actions/runs/52284383832): passed both Linux/Qt 6.8 and Browser/Qt 6.8 WebAssembly jobs. The browser job built the application, verified runtime files, ran the DOM verifier, launched headless Chrome, and passed the startup smoke test.
- [Run 52284361354](https://github.com/grepm/orbit/actions/runs/52284361354): Linux passed; the browser job failed in an earlier DOM-verifier unit-test version. It was superseded by the successful run above.
- Node.js 20 deprecation and cache-service annotations were warnings, not failures in the successful run. Emscripten downloaded successfully.

The Chrome check verifies that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host inside that screen. It does not inspect a real user's display or prove keyboard interaction works.

The component-state and component-inventory deterministic test suites passed in the latest cumulative CI run, alongside the existing native and browser checks.

## What is happening next

The next major task is to turn the existing physics and component primitives into a coherent game core rather than adding disconnected preview features.

1. **Review the consolidated core PR.** PR #11 now targets `main`; PRs #1–#10 are closed as superseded. Their branches and commits are retained, and no code has been merged.
2. **Connect installed mass to the satellite's physical mass model.** Satellite assembly now owns installed components and exposes their aggregate mass. Hull mass and propulsion rules remain unresolved.
3. **Define the flight-command boundary.** Connect keyboard intent to a core command model without putting physics in QML. Keep final thrust strength, fuel use, mass conversion, and repeat timing unresolved until the design supports a decision.
4. **Build transfer planning.** A route must represent a continuous trajectory, not a teleport or a direct altitude assignment. Validate planning separately from execution.
5. **Execute transfers through the fixed-step runtime.** Connect the existing pacing primitive only after trajectory execution is physically and numerically stable.
6. **Add the first salvage loop.** Introduce debris targets, interception/capture, and recovery rules from DESIGN.md before adding resource complexity.
7. **Build campaign systems.** Add fuel, damage, base power and upkeep, docking, saving, and campaign progression as separate testable layers.

The order is deliberate: orbital simulation is the foundation on which navigation and salvage depend. A larger interface or more decorative telemetry would not make the game more playable.

## Browser preview

The WebAssembly target reuses the Qt Quick application rather than maintaining a separate JavaScript game UI. This keeps browser and desktop clients on the same application and simulation code.

The GitHub Pages workflow is manual-only and has not been deployed. Repository Pages is currently disabled. A public preview remains a separate publishing step, not an automatic side effect of CI.

## Pull requests and branches

PR #11 is now the single cumulative core/browser-validation review against `main`. PRs #1–#10 have been closed as superseded; their branches and commits remain intact and their changes are included in PR #11. PR #12 remains a separate manual-only Pages deployment PR based on the core branch. No PR has been merged and no public deployment has been triggered.

## Important limits

- The project is not yet the first playable salvage loop.
- There is no debris field, collision/docking/capture logic, fuel system, resource cargo, base upkeep, campaign save system, or narrative progression in the current preview.
- Satellite assembly now owns installed components and tracks installed mass, but does not yet derive thrust, power, CPU, scoop, or other system performance.
- The flight-command controller reaches the orbital runtime, but keyboard input is not yet wired into it.
- The browser startup smoke test is not a substitute for interactive Chromebook testing.
- Unresolved gameplay decisions remain governed by DESIGN.md; do not invent them just to accelerate implementation.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 WebAssembly: https://doc.qt.io/qt-6.8/wasm.html
- Qt Quick: https://doc.qt.io/qt-6/qtquick-index.html
- Qt QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
