# Orbit Janitor

A standalone, keyboard-first orbital salvage and maintenance game for Linux.

The current plain-language project dashboard is [STATUS.md](STATUS.md). The canonical gameplay specification and decision register is in [DESIGN.md](DESIGN.md). The technical architecture is documented in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), and the current implementation handoff is in [docs/DEVELOPMENT_STATUS.md](docs/DEVELOPMENT_STATUS.md).

## Project status

**Early technical foundation. Not yet a playable salvage game.**

The repository currently contains a live orbital simulation preview, a Qt-independent orbital dynamics core, orbital diagnostics, transfer-time pacing primitives, a core flight-command controller, bounded propellant storage, fuel-backed lateral propulsion, caller-authored continuous transfer burn execution, a satellite component assembly with inventory transfers, and explicit satellite mass accounting. The native Qt application builds and has automated startup and test coverage. A separate Qt WebAssembly build is working in CI, including a headless Chrome startup check, so the same application can be tested in a browser on devices such as Chromebooks.

The browser build is experimental. CI checks the complete Qt runtime package and has now passed a headless Chrome startup smoke test. Interactive testing on a real Chrome/Chromebook device is still required before browser support can be claimed.

## Current technology

- Qt 6.8+ and Qt Quick
- QML presentation and keyboard-driven interface
- C++20 simulation core, independent of Qt
- CMake build system
- GitHub Actions for native and experimental WebAssembly build validation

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
- A component inventory that tracks individual component instances and aggregate mass, plus a validated component-state value model that keeps rarity, inherent quality, condition, and physical mass separate.
- A satellite assembly that transfers component instances between loose inventory and installed ownership, preserving component identity and aggregate mass.
- A satellite mass calculation that combines caller-supplied non-component dry mass, installed component mass, and propellant mass, feeding the Newton's-second-law thrust conversion. It defines no hull or fuel values.
- Read-only live orbital telemetry for eccentricity, periapsis, apoapsis, and orbital period, derived from the existing C++ orbital-elements core.
- Deterministic core tests and Qt application-layer tests, run through CTest.
- A separate CI experiment that attempts to build the Qt Quick application for single-threaded WebAssembly.

The preview deploys a deterministic 7,000 km circular Earth-orbit test scenario and displays the satellite, orbit, orbital radius, speed, simulation time, and step count. This is a technical test scenario, not a confirmed campaign starting orbit.

## Not implemented yet

The project is not yet a playable salvage loop. The core now has a fuel-backed lateral thrust path, but keyboard input is not yet wired through the application layer and the app has not selected authoritative thruster/fuel values. Component state, loose inventory, installed-component ownership, and inventory-to-assembly transfer now exist, but the following major gameplay systems remain outstanding:

- Application-level propulsion configuration, thruster curves, and approved component-derived propulsion/performance relationships. The core tank and fuel-backed thrust primitives require caller-supplied values; the application has not selected final fuel capacity, mass flow, force, or component-performance values.
- Transfer planning, route/waypoint generation, and the navigation UI. The core can execute an explicit burn sequence but does not yet calculate one.
- Computer-generated route recommendations and manual waypoint plotting.
- Debris targets, interception, docking, and salvage collection.
- Application-integrated fuel, thrust consumption, damage, and repairs.
- Orbital-base maintenance, campaign progression, and saving.
- Finished gameplay interface and interactive Chromebook/browser validation.

These systems must follow the confirmed decisions in [DESIGN.md](DESIGN.md). Unresolved gameplay details must not be invented merely to make a prototype appear complete.

## Build the native application

Install Qt 6.8 or newer, CMake, and a C++20 compiler. Ensure the Qt Quick Controls and Layouts QML modules are available at runtime.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/orbit-janitor
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for dependency boundaries, performance rules, and the current WebAssembly experiment.

## Browser direction

The browser experiment uses Qt for WebAssembly to reuse the existing Qt Quick interface and C++ application layer. It is not a separate web implementation and is not yet a supported release target. CI packages the generated HTML, JavaScript, WebAssembly binary, Qt loader, and Qt splash asset as one artifact, then runs a headless Chrome startup check. The latest full run passed. That check is not a substitute for interactive testing of rendering, keyboard focus/input, and simulation behaviour when the tab is backgrounded on a real Chromebook.

## Contributing and design changes

Check [DESIGN.md](DESIGN.md) before changing gameplay rules. Keep core simulation code independent of Qt, keep QML out of authoritative physics, and use draft pull requests for review. Do not merge the current stacked pull requests without explicit project-owner approval.
