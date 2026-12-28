# Orbit Janitor

A standalone, keyboard-first orbital salvage and maintenance game for Linux.

The canonical game design and decision record is in DESIGN.md.
Implementation boundaries and build instructions are in docs/ARCHITECTURE.md.\nCurrent implementation status and handoff steps are in docs/DEVELOPMENT_STATUS.md.

## Technology

- Qt 6.8+ / Qt Quick
- QML presentation
- C++20 simulation core
- CMake build system

The standalone desktop application does not depend on Quickshell or Omarchy.
The Qt-independent core is deliberately kept separate from presentation and
platform layers so a future browser client can be evaluated without rewriting
simulation rules. A browser release is exploratory, not currently a target.

## Current foundation

- A C++ application entry point loading an embedded QML module.
- A dark semantic-token theme baseline and reusable viewport/telemetry shell.
- A Qt-facing simulation controller with event-loop scheduling, explicit
  stopped/running/paused states, and read-only telemetry for QML.
- A Qt-independent C++ core with vector math, a bounded fixed-step clock, the first Earth-centred orbital dynamics implementation, derived orbital elements, configurable transfer-time pacing, and a headless orbital runtime that connects fixed-step scheduling to orbital integration.
- Headless core, orbital-dynamics, orbital-elements, orbital-runtime, and transfer-pacing tests plus Qt application-layer tests registered with CTest.
- GitHub Actions CI that configures, builds, smoke-tests application startup,
  and runs the core, orbital, orbital-runtime, pacing, and application-layer test suites.

The runtime starts only when explicitly requested; the idle application does
not advance simulation time. The initial orbital core models Earth-centred
Newtonian gravity and accepts thrust acceleration. The pacing core can map a
physical transfer duration to a configurable real-time duration capped at two
minutes; trajectory planning and transfer execution remain unimplemented. The historical Quickshell prototype is
not part of this app.

## Build

Install Qt 6.8 or newer, CMake, and a C++20 compiler. Ensure the Qt Quick
Controls and Layouts QML modules are available at runtime.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/orbit-janitor

See docs/ARCHITECTURE.md for design boundaries and performance rules.
