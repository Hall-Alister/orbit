# Orbit Janitor

A keyboard-first orbital salvage and maintenance game. The primary product is a standalone Linux desktop game. A playable browser build is also a desired delivery outcome for now because Arch Linux is not available for testing.

The current plain-language project dashboard is [STATUS.md](STATUS.md). The canonical gameplay specification and decision register is in [DESIGN.md](DESIGN.md). The technical architecture is documented in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and the current implementation handoff is in [docs/DEVELOPMENT_STATUS.md](docs/DEVELOPMENT_STATUS.md).

## Project status

**First playable flight slice implemented. Not yet a playable salvage game.**

The repository contains a playable orbital flight slice built on a Qt-independent orbital dynamics core: a live Earth-centred Canvas viewport with a visible moving satellite, flight trail, orbit paths, and selected/other prototype transfer previews; keyboard-only deploy, pause, resume, stow, manual thrust, transfer selection, commit, and abort; a flight-computer status panel; propellant and orbit telemetry; bounded propellant storage; fuel-backed lateral propulsion; continuous paced transfer execution; a prototype navigation catalog; a satellite component assembly with inventory transfers; and explicit satellite mass accounting. The native Qt application builds and has automated startup and test coverage. A separate Qt WebAssembly build is working in CI, including a headless Chrome startup check and a real-browser keyboard interaction check, so the same application can be tested in a browser on devices such as Chromebooks.

Browser gameplay is a desired delivery outcome for now. CI checks the complete Qt runtime package and has passed a headless Chrome startup smoke test. Interactive testing on a real Chrome/Chromebook device is still required before browser gameplay can be claimed complete. A manual-only Pages workflow is prepared in [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md); it has not been deployed.

## Current technology

- Qt 6.8+ and Qt Quick
- QML presentation and keyboard-driven interface
- C++20 simulation core, independent of Qt
- CMake build system
- GitHub Actions for native and WebAssembly build validation

The standalone desktop application does not depend on Quickshell or Omarchy. Optional Omarchy integration may be considered later. The core is kept separate from presentation and platform code so another client can be evaluated without rewriting simulation rules.

## Implemented foundation

- A Qt application entry point loading an embedded QML module.
- A dark semantic-token theme baseline and reusable orbital viewport/telemetry shell.
- A Qt-facing simulation controller with explicit stowed, running, and paused states.
- A bounded fixed-step simulation clock, defaulting to 120 Hz.
- Earth-centred two-dimensional gravity and thrust integration using a velocity-Verlet step.
- Derived orbital diagnostics including specific energy, angular momentum, eccentricity, and periapsis.
- Configurable transfer-time pacing primitives, with a hard 120-second real-time ceiling.
- A headless orbital runtime connecting fixed-step scheduling to orbital integration.
- A core flight-command controller that converts caller-supplied thrust force and total mass into lateral acceleration using Newton's second law.
- A bounded propellant tank that validates capacity, consumption, and refill operations, plus tank-backed satellite mass accounting.
- A fuel-backed propulsion controller that consumes caller-supplied propellant mass flow over a caller-supplied frame duration and applies lateral acceleration to the orbital runtime. It does not invent thruster output or fuel-use values.
- A transfer burn-sequence executor that advances caller-authored manoeuvre segments one fixed simulation step at a time, recalculates mass from current tank contents, and supports cancellation and fuel-exhaustion aborts. A paced execution adapter connects those sequences to measured wall-clock time, retaining fractional step credit and exposing progress without calculating routes or waypoints.
- A fixed-step manual flight controller that integrates sustained A/D or H/L thrust through the existing propulsion and orbital path, consumes propellant at the prototype flow rate, and supports neutral coasting, pause, fuel exhaustion, and bounded catch-up. A clearly labelled prototype coast time scale of 30x keeps orbital motion visible and manual thrust meaningful during short sessions; it is an engineering placeholder, not final pacing or balance.
- Core orbital trajectory sampling and private transfer previews. A preview simulates a private copy of the current state, tank, and burn sequence to return the burn arc, resulting bound orbit, and predicted orbital elements without mutating the live flight.
- A prototype navigation slice with two inspectable lateral-arc burn plans, explicit propellant and time estimates, and keyboard-only selection, commit, and abort controls. Committing a plan drives the existing paced burn executor continuously; it never assigns a new orbital state. The values, arc labels, 30x coast scale, and preview geometry are engineering placeholders, not final balance, destinations, or route geometry.
- A dynamic Canvas orbital viewport with an Earth reference disc, current orbit, thickened selected transfer arc and predicted orbit, muted dotted alternative plan, flight trail, oriented satellite marker, thrust indicator, legend, and keyboard hint. View range fits the current paths and satellite without QML owning physics.
- A flight computer message strip and expanded telemetry panel with propellant kg/bar, thrust and transfer status, predicted post-burn orbit, transfer progress, commit/abort controls, and orbital diagnostics. All controls are keyboard-first and panel buttons do not take keyboard focus.
- A component inventory that tracks individual component instances and aggregate mass, plus a validated component-state value model that keeps rarity, inherent quality, condition, and physical mass separate.
- A satellite assembly that transfers component instances between loose inventory and installed ownership, preserving component identity and aggregate mass.
- A satellite mass calculation that combines caller-supplied non-component dry mass, installed component mass, and propellant mass, feeding the Newton's-second-law thrust conversion. It defines no hull or fuel values.
- Read-only live orbital telemetry for eccentricity, periapsis, apoapsis, and orbital period, derived from the existing C++ orbital-elements core.
- Deterministic core tests and Qt application-layer tests, run through CTest.
- A CI job that builds the same Qt Quick application for single-threaded WebAssembly, runs a headless Chrome startup check, and runs a real-browser keyboard interaction check through Chrome DevTools. The interaction check sends live key events for deploy, thrust, pause, selection, commit, progress, abort, and stow, verifies visible state changes and pause stability with screenshots, and uploads the screenshots as CI diagnostics.

The preview deploys a deterministic 7,000 km circular Earth-orbit test scenario and displays the satellite, orbit, orbital radius, speed, simulation time, step count, and the prototype transfer selection and commit controls. This is a technical test scenario, not a confirmed campaign starting orbit.

## Not implemented yet

The project is not yet a playable salvage loop. The core has fuel-backed lateral thrust and a prototype transfer flow, and keyboard input drives transfer selection and commit, but final gameplay values and the following major systems remain outstanding:

- Application-level final propulsion configuration, thruster curves, fuel capacity, mass flow, force, and approved component-derived propulsion/performance relationships. Manual flight and the prototype navigation slice use clearly labelled placeholder values; they do not select final balance.
- Final transfer planning, destination selection, route/waypoint generation, and manual navigation UI. The prototype navigation slice supplies only two fixed arc burn plans; it does not solve routes, calculate final geometry, or implement manual waypoint plotting.
- Computer-generated route recommendations and manual waypoint plotting.
- Debris targets, interception, docking, and salvage collection.
- Final fuel, mass, thrust consumption, damage, and repair rules integrated across the whole expedition.
- Orbital-base maintenance, campaign progression, and saving.
- Finished gameplay interface and interactive Chromebook/browser validation. The flight slice is implemented for both Linux and WebAssembly, but real-device browser interaction and sustained-input validation remain outstanding.

These systems must follow the confirmed decisions in [DESIGN.md](DESIGN.md). Unresolved gameplay details must not be invented merely to make a prototype appear complete.

## Controls

- Press `Space` to deploy the satellite, pause a running simulation, or resume a paused one.
- Hold `A` or `H` for left manual thrust, and `D` or `L` for right manual thrust. Manual thrust consumes propellant while applied and stops when steering returns to neutral or the tank is empty.
- Press `X` to stow and reset the current flight.
- Press `[` or `]` to select the previous or next prototype transfer plan.
- Press `Enter` to commit the selected prototype transfer after deploying the satellite.
- Press `Backspace` to abort the active transfer.

Manual steering is locked while an automatic transfer burn is running. The prototype transfer plans, 30x coast time scale, and engineering values are placeholders. They are not final destinations, route geometry, pacing, or balance, and manual waypoint plotting remains deferred.

## Build the native application

Install Qt 6.8 or newer, CMake, and a C++20 compiler. Ensure the Qt Quick Controls and Layouts QML modules are available at runtime.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/orbit-janitor
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for dependency boundaries, performance rules, and the WebAssembly delivery details.

## Browser direction

Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The browser build uses Qt for WebAssembly and reuses the existing Qt Quick interface and C++ application layer, including manual flight and the prototype transfer controls; it is not a separate web implementation. The standalone Linux desktop remains the primary product.

CI packages the generated HTML, JavaScript, WebAssembly binary, Qt loader, and Qt splash asset as one artifact, then runs a headless Chrome startup check and a real-browser keyboard interaction check. The interaction check drives the served app with Chrome DevTools key events and verifies deploy, sustained motion, held manual thrust, pause stability, plan selection, commit, progress, abort, and stow through rendered screenshot changes; screenshots are retained as CI diagnostics. That automated check is not a substitute for interactive testing of rendering/input feel and simulation behaviour when the tab is backgrounded on a real Chromebook. See [docs/BROWSER_PREVIEW.md](docs/BROWSER_PREVIEW.md) for the manual Pages preview workflow. Public hosting is separate from CI and requires explicit approval.

## Contributing and design changes

Check [DESIGN.md](DESIGN.md) before changing gameplay rules. Keep core simulation code independent of Qt and keep QML out of authoritative physics. Do not publish a public browser build without explicit project-owner approval.
