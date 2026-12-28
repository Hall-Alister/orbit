# Transfer-time pacing

**Status:** Initial pacing model, approved 28 December 2026  
**Repository:** https://github.com/grepm/orbit

## Player-facing rule

Transfers are not instantaneous orbit changes. They remain simulated journeys,
and a transfer with a longer physical duration should take longer in real time.
However, the player should not have to wait through hours or days of orbital
travel at real-world speed.

The initial default presentation range is 5 to 120 seconds. The upper limit is
two minutes. The player may customise the pacing by changing the minimum
presentation duration, maximum presentation duration, and reference transfer
duration. The configured maximum may be lowered, but cannot exceed 120 seconds.

## Mapping

For physical transfer duration (T), reference duration (R), minimum real
duration (m), and maximum real duration (M):

[
f = \frac{T}{T+R}
\]

[
t_{real} = m + f(M-m)
\]

This gives a monotonic, diminishing-returns curve:
- Very short transfers remain near the minimum.
- Longer transfers take progressively longer.
- The configured maximum is approached asymptotically.
- A larger transfer does not become shorter merely because it is more complex.

The default reference transfer is one simulated day. At that duration the
real-time presentation is halfway between the default minimum and maximum.

The returned simulation rate is (T / t_{real}). The orbital integrator
continues using its fixed timestep; the application uses this rate to determine
how much simulation time to advance per real second during an active transfer.

## Implementation boundary

The current code calculates pacing and the required simulation rate. It does
not yet start/stop a transfer, execute a route, update QML progress, or connect
the rate to SimulationController. Those responsibilities belong to the
transfer-execution layer, which must be designed after the trajectory solver.

The pacing utility is Qt-independent and validates its inputs/settings. Its
tests verify monotonicity, the two-minute ceiling, custom settings, rate
consistency, and invalid-input rejection.
