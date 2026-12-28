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
- **Thrust physics:** converts caller-supplied thrust force in newtons and total mass in kilograms to acceleration in km/s² using Newton's second law. Invalid or overflowing inputs are rejected.
- **Flight-command controller:** stores left/right/neutral steering intent, resolves it against current orbital velocity, converts caller-supplied force and total mass into acceleration, and applies the result to the runtime. Keyboard mapping now reaches this controller through the Qt application adapter. The current UI exposes steering intent, but does not apply thrust because force, mass composition, thruster curves, and fuel use are not yet defined.
- **Component state model:** records the confirmed component families and keeps rarity, inherent quality, condition, and physical mass separate. Validation does not define rarity tiers, slots, recipes, or balance values.
- **Component inventory:** stores individual component instances, supports adding/removing them, and tracks aggregate physical mass. There is no arbitrary capacity or slot rule.
- **Satellite assembly:** owns installed component instances, supports install/uninstall and transfers to/from loose inventory, counts component families, and derives installed component mass. Failed transfers preserve both owners. It does not define slots, compatibility, recipes, or performance bonuses.
- **Satellite mass accounting:** sums caller-supplied non-component dry mass, installed component mass, and propellant mass. It defines no hull mass or fuel rules.
- **Qt application adapter:** deploy, pause, resume, and stow controls plus live telemetry and keyboard steering intent.
- **Qt Quick interface:** dark orbital viewport, telemetry panel, and visible steering-intent status.
- **Automated validation:** native Qt build, application startup check, CTest, WebAssembly build/package checks, and headless Chrome startup smoke test.

The preview's 7,000 km circular orbit is a deterministic engineering test scenario. It is not a confirmed campaign starting orbit.

## Latest validation

- [Run 52299330830](https://github.com/grepm/orbit/actions/runs/52299330830): passed both Linux / Qt 6.8 and Browser / Qt 6.8 WebAssembly jobs. Linux configured, built, launched the application, and passed CTest. Browser configured and built the WebAssembly app, verified the complete runtime, passed the DOM smoke verifier, launched headless Chrome, and uploaded the browser build.
- [Run 52284383832](https://github.com/grepm/orbit/actions/runs/52284383832): earlier successful Linux and browser baseline.
- The latest successful run above validates the mass-accounting and thrust-physics integration at commit `be331e3d6bdfca38af46c871d69f0a2ad29491d8`. Keyboard-input work is newer and must pass its own CI run before it is considered validated.

The Chrome check verifies that Qt hides its loading spinner, reveals the application screen, and creates its rendering shadow host inside that screen. It does not inspect a real user's display or prove keyboard interaction works.

## What is happening next

1. **Validate keyboard intent integration.** A/D and H/L key-down/up events now feed the core FlightCommandController through the application adapter. The UI deliberately reports intent without applying thrust until propulsion force, total mass, and fuel rules are defined.
2. **Define the fuel/propulsion relationship.** The physics core accepts force and total mass; component performance and fuel consumption remain design decisions.
3. **Build transfer planning.** Routes must represent continuous trajectories, not teleports or direct altitude assignments. Validate planning separately from execution.
4. **Execute transfers through the fixed-step runtime.** Connect transfer pacing only after trajectory execution is physically and numerically stable.
5. **Add the first salvage loop.** Introduce debris targets, interception/capture, and recovery rules from DESIGN.md before adding resource complexity.
6. **Build campaign systems.** Add fuel, damage, base power and upkeep, docking, saving, and campaign progression as separate testable layers.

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
- Steering input currently records player intent only; no thrust is applied until propulsion rules are defined.
- The browser startup smoke test is not a substitute for interactive Chromebook testing.
- Unresolved gameplay decisions remain governed by DESIGN.md; do not invent them just to accelerate implementation.

## References

- Repository: https://github.com/grepm/orbit
- Qt 6.8 keyboard input: https://doc.qt.io/qt-6.8/qtquick-usecase-userinput.html
- Qt 6.8 keyboard focus: https://doc.qt.io/qt-6.8/qtquick-input-focus.html
- Qt 6.8 Quick: https://doc.qt.io/qt-6.8/qtquick-index.html
- Qt QML/CMake integration: https://doc.qt.io/qt-6/qtqml-cmake-integration.html
