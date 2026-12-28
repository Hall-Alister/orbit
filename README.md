# Orbit Janitor

A keyboard-first orbital salvage game built as an Omarchy Quickshell plugin.
Pilot a modular maintenance satellite, recover rare components, and build up
enough propellant to transfer to Mars.

See [DESIGN.md](DESIGN.md) for the broader game direction and staged roadmap.

## Current stage

The first playable slice has a simplified two-dimensional gravity model,
inertial flight, counter-thrust, fuel and battery use, salvage collection,
part condition and mass, and an initial Mars transfer. The game runs in QML
and JavaScript so it can load directly inside Omarchy's existing Quickshell
process without a separately installed executable.

## Controls

| Key | Action |
| --- | --- |
| `Space` | Start or pause the simulation |
| `W` / `A` / `S` / `D` or arrow keys | Burn in that screen direction |
| `B` | Assemble a satellite if the required parts are in inventory |
| `L` | Attempt a Mars transfer (requires 82 fuel) |
| `R` | Start a new run |
| `Escape` | Close the panel |

Burns use propellant and battery charge. The satellite keeps drifting after a
burn, and a counter-burn is needed to slow down. Added parts increase mass,
which reduces acceleration for the same thruster force.

## Install for local development

Copy this folder to `~/.config/omarchy/plugins/io.github.orbitjanitor.orbit-janitor/`,
then run `omarchy plugin validate ~/.config/omarchy/plugins/io.github.orbitjanitor.orbit-janitor`
and `omarchy-shell shell rescanPlugins`. Add the bar widget from Omarchy's
plugin settings.

## Development

The simulation rules live in `OrbitModel.js`; `Panel.qml` owns the Quickshell
panel lifecycle and `GameView.qml` draws the playfield and forwards keyboard
input. Colors come from Omarchy's live `Commons.Color` palette.

Rust was considered for the simulation, but this development environment does
not include `cargo` or `rustc`. A standalone Rust engine would also require a
compiled sidecar in each plugin install. The current 2D simulation is small
enough for QML JavaScript; the mechanics are kept isolated for a future port
if profiling shows a need.
