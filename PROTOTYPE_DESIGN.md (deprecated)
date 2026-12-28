# Orbit Janitor design

## Pitch

Keep the orbit clean, keep your tiny robot alive. A keyboard-first, retro
salvage game where inertia and a growing pile of hardware make every burn
matter. The player starts with one service satellite, recovers parts from
debris, builds replacement craft, and eventually spends a large fuel reserve
to reach Mars.

## Play loop

1. Burn in short bursts to line up with drifting scrap and parts.
2. Keep enough propellant and battery charge to steer and counter-burn.
3. Recover components with different mass, rarity, condition, and shape.
4. Repair or replace the active satellite when a full component set is found.
5. Build fuel reserves, then make a committed transfer to a new planet.

Gravity is a simplified two-dimensional central field. The craft retains
velocity after thrust stops. Counter-thrust spends fuel to slow down. Added
hardware increases mass, so the same thruster force produces less acceleration
(`F = ma`). The HUD can show `Δv = impulse / mass` as the mission computer's
practical rule; `E = mc²` is flavor text, not a flight equation in this model.

## Parts

Each component has a form, mass, rarity, and condition from 1 to 100 percent.
Condition changes the component's effect and its pixel-art appearance.

| Component | Gameplay role | Visual cue |
| --- | --- | --- |
| CPU | Improves the collection scan / capture radius | Small square board |
| Battery | Raises stored electrical charge capacity | Block with a terminal nub |
| Solar panel | Recharges electrical charge over time | Flat segmented wing |
| Insulation | Reduces component damage on impact | Diamond-shaped wrap |
| Thruster | Sets the force available per burn | Tapered nozzle |
| Collection port | Increases the salvage capture radius | Side arm and scoop |

Fuel is propellant, separate from battery charge. Fuel tanks are salvage
pickups, while solar panels recharge the battery. Rare parts appear less often
and can have poor condition; Mars has better salvage odds but more traffic.
Every active component is drawn separately, so a satellite's outline reflects
its actual build.

Satellite assembly consumes one recovered part of each required kind. It
replaces the active craft, preserving the choice between continuing to fly a
damaged, familiar build or committing a scarce set of parts to a fresh one.

## Planets

The starting Earth orbit teaches steering and resource use. A Mars transfer
currently needs 82 fuel. Mars has a denser salvage field and crossing paths
with a satirical swarm of communications cubes called “Starlint.” They are
hazards rather than collectible parts. Later stages can add return windows and
more generated orbital regions for an endless route.

## Omarchy presentation

The game is a Quickshell bar widget that opens a floating, keyboard-focused
panel. It uses the active Omarchy foreground, background, accent, muted, and
urgent colors, so the desktop's selected theme carries through without a
separate palette setting. The requested Gruvbox, Matte Black, and Retro 82
looks are supplied by those active Omarchy themes. The interface uses a
compact pixel/terminal treatment, orbital trails, module health readouts, and
mission-computer formulas. Scanlines and screen shake remain optional future
effects.

## Stages

1. **Core mechanics:** gravity, inertial movement, burns, fuel and charge,
   salvage, damage, part stats, assembly, and first planet transfer.
2. **Graphical panel:** theme-aware orbital display, keyboard controls, craft
   silhouette, status data, and salvage inventory.
3. **Depth and polish:** more part variety, better balancing, rare salvage
   routes, local high scores, visual effects and accessibility settings,
   then further planetary zones.

The first two stages are represented in the current prototype. Exact rarity,
fuel costs, and physics constants are balancing values and will change as the
game is played.
