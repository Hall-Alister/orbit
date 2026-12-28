# Orbital simulation core

**Status:** Initial implementation baseline  
**Design approval:** 28 December 2026  
**Repository:** Hall-Alister/orbit

## Approved model

The game uses a two-dimensional Earth-centred coordinate system, with position
in kilometres and time in seconds. Gravity is simplified Newtonian point-mass
gravity using Earth's gravitational parameter. Thrust is included as an
acceleration input. This is the first simulation layer, not a complete flight
or transfer system.

The initial implementation uses the rounded Earth gravitational parameter
GM = 398600 km^3/s^2, consistent with NASA's Earth Fact Sheet:
https://nssdc.gsfc.nasa.gov/planetary/factsheet/earthfact.html

## Implemented boundary

- `OrbitalState` stores Earth-relative position and velocity.
- `OrbitalSimulation` computes central gravitational acceleration and accepts
  a constant thrust-acceleration vector for each integration step.
- The integrator uses a kick-drift-kick velocity-Verlet step.
- Invalid input, non-finite intermediate values, and the point-mass singularity
  at the coordinate origin are rejected without partially mutating state.
- The caller remains responsible for the fixed timestep, thrust generation,
  fuel use, mass-to-acceleration conversion, collision handling, orbital
  transfers, and gameplay rules.

The acceleration interface is deliberate: the simulation core does not yet
assume a thruster design, fuel model, or component mass rules. Those belong to
later systems once their gameplay details are designed.

## Coordinate convention

The first implementation treats the axes as a non-rotating Earth-centred
Cartesian frame for the two-body approximation. The visual map can choose its
screen orientation separately. This is an implementation convention, not a
commitment to model Earth's rotation, oblateness, atmosphere, or third-body
effects.

## Validation

The orbital test suite checks:
- Gravity points toward Earth's centre.
- A circular orbit remains bounded over repeated fixed-size steps.
- Thrust modifies the trajectory while gravity remains active.
- Invalid inputs and the central singularity are rejected safely.
- Failed steps leave the supplied state unchanged.

These tests validate the numerical foundation only. They do not establish
gameplay balance, transfer-planning quality, collision behaviour, or a final
time scale for the player.
