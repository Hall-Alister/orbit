# Derived orbital elements

**Status:** Initial mathematical utility layer  
**Repository:** Hall-Alister/orbit

This module derives two-body orbital quantities from an instantaneous
Earth-centred position and velocity. It is independent of Qt and does not
advance the simulation.

It currently reports:
- Specific orbital energy.
- Specific angular momentum (the signed out-of-plane scalar for a 2D model).
- Eccentricity vector and eccentricity.
- Periapsis distance.
- Semi-major axis when finite and defined.
- Apoapsis distance and orbital period for bound elliptical trajectories.

Hyperbolic trajectories have a negative semi-major axis and do not have an
apoapsis or orbital period. Invalid states and undefined central-force
quantities return no result.

These values are mathematical diagnostics for future telemetry and route
planning. They do not yet define what the player sees, how routes are
recommended, or how a transfer is executed.
