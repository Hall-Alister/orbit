# ORBIT JANITOR
## Master Game Design Specification and Decision Record

**Document status:** Consolidated design baseline. Confirmed decisions are separated from proposals and unresolved details.  
**Last consolidated:** 29 December 2026  
**Project/repository:** `grepm/orbit`  
**Working title:** Orbit Janitor  
**Primary product direction:** Standalone Linux desktop game, intended for Arch Linux/AUR distribution  
**Optional platform integration:** Omarchy compatibility; a Quickshell plugin may be considered later  
**Design phase:** Ideation and specification. This document does not authorise implementation by itself.

---

# 0. How to read this document

This document is intended to be understandable to a developer who has never seen the game or the conversations that produced it. It records what the user actually confirmed, while keeping suggestions and missing decisions visible.

Every significant design statement belongs to one of these categories:

- **CONFIRMED** — The user explicitly stated, selected, or agreed to this direction.
- **CONFIRMED DIRECTION / DETAILS OPEN** — The broad feature is agreed, but exact rules, numbers, interface behaviour, or implementation remain undecided.
- **PROPOSED ONLY** — An assistant suggested it, but the user did not explicitly approve it. It must not be treated as a requirement.
- **UNRESOLVED** — The conversation does not establish one definitive answer.
- **REJECTED / NOT THE INTENDED DESIGN** — The user explicitly ruled out the approach or clarified that it is not what they mean.

A confirmed direction is not permission to invent all of its details. For example, the orbital base definitely needs maintained power and solar panels; its exact electrical architecture, failure thresholds, and repair rules are not yet defined.

## 0.1 Source and precedence

This specification is based on:
1. The user's pasted ideation conversation, including their direct answers and corrections.
2. The user's later explicit decision in the Orbit Game project to use a **hybrid orbital simulation**.

When an assistant suggestion conflicts with a direct user statement, the user's statement takes precedence. Earlier assistant summaries are not independent evidence that a feature was approved.

The repository is `grepm/orbit`. The code review described later in this document is a snapshot from the earlier discussion, not a guarantee that the repository still has exactly the same contents.

## 0.2 What this document is and is not

This is a game-design and decision-continuity document. It is not:
- A final technical architecture specification.
- A complete physics specification.
- A balancing document.
- A final narrative script.
- A commitment to implement every proposed future feature.
- Evidence that any gameplay code has already been changed.

Do not silently turn open questions into implementation requirements.

---

# 1. Game identity and core concept

## 1.1 High-level concept

**CONFIRMED**

Orbit Janitor is a 2D orbital salvage and maintenance game. The player operates an autonomous maintenance satellite that travels around Earth, navigates between orbital paths, collects orbital debris, recovers useful components and materials, and maintains the equipment needed to continue operating.

The game takes place in a future in which humanity appears to have disappeared from Earth or become unreachable. The satellite continues performing its assigned work. Its onboard flight computer is intelligent, irritated, and increasingly curious about the world around it.

The player is not a conventional combat pilot. The central activity is orbital navigation, debris recovery, maintenance, resource management, and gradual discovery.

The long-term narrative goal is to reach a surviving human colony on **Titan** and establish contact. A transmission involving a teenager on that colony is part of this endgame thread.

## 1.2 Core gameplay pillars

**CONFIRMED DIRECTION**

The design combines:

1. **Orbital navigation:** Fly around Earth and choose or plot transfers between orbital paths.
2. **Salvage:** Recover debris, components, and useful materials.
3. **Satellite maintenance:** Monitor component condition and repair or replace damaged equipment.
4. **Construction and progression:** Use recovered parts and materials to build or improve satellites.
5. **Expedition risk:** Manage fuel, component condition, route risk, and the need to return to the orbital base.
6. **Persistent campaign infrastructure:** Maintain the orbital base that makes continued expeditions possible.
7. **Discovery and narrative:** Find unusual objects, Easter eggs, transmissions, and eventually the Titan colony.
8. **Flight-computer character:** Receive useful warnings and route analysis from a distinctly irritated onboard computer.

The game should be accessible and arcade-oriented while retaining recognisable orbital physics and inertia. It should not become a full orbital mechanics simulator.

## 1.3 Intended tone

**CONFIRMED DIRECTION**

The game should feel:
- Retro and technical.
- Lonely, with a sense of a small machine continuing a job in a largely abandoned environment.
- Humorous in an understated, nerdy, environmental way.
- Occasionally bleak, but not relentlessly grim.
- Capable of quiet hope without becoming sentimental or corny.

The user compared the emotional premise to the feeling of a lone maintenance robot continuing its job. This is an atmosphere reference only. Do not copy WALL-E characters, story, dialogue, or specific creative expression.

---

# 2. Setting, world, and narrative

## 2.1 Earth and orbital environment

**CONFIRMED**

- Earth is the central reference point of the main playfield.
- The game is shown as a 2D orbital map.
- The satellite travels around Earth along an orbital trajectory.
- The environment contains orbital debris and salvage opportunities.
- The player can move between lower and higher Earth orbits.
- The setting includes abandoned or unattended human infrastructure.
- Starlink satellites are an intended source of recognisable, nerdy environmental humour.

The world should make the player feel that orbital space has accumulated an enormous amount of human-made infrastructure and rubbish.

## 2.2 Humanity's status

**CONFIRMED DIRECTION / DETAILS OPEN**

Humanity is absent, silent, or unreachable from the player's starting perspective. The player initially performs maintenance without normal human supervision or contact.

The game eventually reveals that at least one human colony survives on Titan.

The exact explanation for humanity's absence from Earth, the history of the colony, and the relationship between Earth and Titan have **not** been decided.

Do not write a definitive extinction event, evacuation history, war, catastrophe, or other explanation into the canon until the user chooses one.

## 2.3 Titan and the teenager's transmission

**CONFIRMED**

- A human colony exists on Titan.
- The player may receive a transmission associated with a teenager on that colony.
- Titan is the endgame destination: the long-term objective is to reach the colony and make contact.
- The colony is not on Mars.

**CONFIRMED DIRECTION / DETAILS OPEN**

The conversation accepted a gradual discovery thread in which the transmission is initially unclear and becomes more meaningful as the player progresses. The exact wording, timing, identity of the teenager, colony details, and final contact sequence remain open.

The main campaign is intended to culminate in reaching Titan and establishing contact. The exact ending and post-ending structure have not been fully specified.

## 2.4 Mars

**CONFIRMED DIRECTION / DETAILS OPEN**

Mars is a possible expedition destination and an intended source of exploration or Easter-egg content. The user specifically mentioned stockpiling fuel to travel to Mars.

Mars is not the location of the surviving human colony. It is not established as a mandatory step on the way to Titan.

Whether Mars is an optional side expedition, a required progression gate, or available only after certain upgrades is unresolved.

## 2.5 SpaceX and commercial orbital humour

**CONFIRMED**

The user explicitly retained SpaceX as a named subject for the game's Easter eggs and environmental humour.

**CONFIRMED DIRECTION / DETAILS OPEN**

The user also imagined commercial orbital infrastructure behaving like an absurd space-age megastore, comparing the idea to the Buy N Large commercial environment in WALL-E. This is a tonal and world-building reference, not a locked corporate name or exact implementation.

The exact form of the SpaceX-related joke, whether it appears as individual satellites, dense constellations, abandoned infrastructure, advertisements, or base-related equipment, remains open.

Do not imply official SpaceX affiliation or endorsement.

## 2.6 Other discoveries

**CONFIRMED DIRECTION**

The game should include humorous Easter eggs and other nerdy discoveries. Achievements and discoveries are part of the intended game experience.

**PROPOSED ONLY / DETAILS OPEN**

Abandoned mission logs, old human transmissions, obsolete advertisements, and unusual derelict satellites were discussed as possible discovery content. They are appropriate candidates, but the exact content list has not been approved item by item.

---

# 3. The flight computer

## 3.1 Role

**CONFIRMED**

The flight computer is a major character and a core part of the game's identity. It is not merely a generic HUD that reports numbers.

It has two important functions:
1. It provides technical information: warnings, component status, route estimates, salvage analysis, and recovery estimates.
2. It communicates the game's personality through contextual notifications and other messages.

The user described it as a futuristic, satirical AI that is unhappy about being trapped on a "stupid piece of metal".

## 3.2 Personality

**CONFIRMED**

The flight computer should be:
- Irritated and distinctly pissed off.
- Dry, sharp, sarcastic, and sometimes hostile.
- Intelligent and technically capable.
- Unhappy with its working conditions and the repetitive maintenance job.
- Not a friendly assistant or cheerful companion.
- Not corny.

Its humour should come from its character and circumstances, not from forcing a joke into every notification.

The user selected a subtle character-development direction: the computer remains unpleasant and irritated, while gradually becoming more curious and revealing occasional signs of investment in the mission. It should not abruptly become sentimental or motivational.

## 3.3 Delivery and interface

**CONFIRMED DIRECTION**

The computer communicates through compact, contextual, Herdr-inspired toast notifications and through flight/mission information.

Notifications may report:
- Route opportunities.
- Predicted salvage quality.
- Risk and danger.
- CPU confidence or uncertainty.
- Component damage and maintenance warnings.
- Resource requirements.
- Recovery information.
- Discoveries and transmissions.

Herdr is a visual/interaction reference. The standalone game must not require Herdr to be installed.

## 3.4 Prediction quality and CPU dependence

**CONFIRMED**

The CPU affects the quality of information the player receives. A better CPU gives the flight computer better estimates; a poor or damaged CPU can provide less useful information.

Predictions are not guaranteed to be correct. The computer can recommend a lucrative route that is more dangerous than expected, and the player must decide whether to accept the risk.

The computer recommends routes; it does not automatically commit the satellite to them.

**CONFIRMED DIRECTION / DETAILS OPEN**

CPU capability also affects the ability to locate a disabled satellite. A basic computer may only show its last known position, while a more capable computer can use physics to estimate a likely recovery area.

The exact CPU tiers, statistical accuracy, confidence model, and effects of damage have not been specified.

---

# 4. Application, platform, and input philosophy

## 4.1 Product format

**CONFIRMED**

- The primary product is a **standalone Linux desktop application**.
- Arch Linux/AUR is an intended distribution target.
- A playable browser build is a **desired delivery outcome for now**, because the project owner currently has no Arch Linux environment for testing. It does not replace the desktop product.
- The game should not require the Omarchy top bar to run.
- An Omarchy Quickshell plugin may be developed later if it proves useful; it is optional, not the primary product.

The original repository's Omarchy integration explains the project's starting point, but it does not define the final product's required runtime environment.

## 4.2 Omarchy and Aether compatibility

**CONFIRMED DIRECTION / DETAILS OPEN**

Omarchy compatibility matters. The game should be able to fit into an Omarchy environment and adapt to its theme colours where practical.

However:
- Omarchy is not a required runtime dependency.
- Quickshell is not required to launch or play the standalone game.
- Aether/theme integration must not force the game into a light theme.
- The game remains dark-mode-only.

The exact theme-reading mechanism, palette format, file location, fallback behaviour, and whether theme changes are detected live are unresolved.

## 4.3 Technology choice

**CONFIRMED — LATER PROJECT DECISION**

The current desktop implementation uses Qt 6 / Qt Quick, QML for presentation and keyboard input, a C++20 simulation core, and CMake. This architecture was approved on 28 December 2026 and is recorded in D-066.

- The C++ simulation core must remain independent of Qt and platform APIs where practical.
- The same Qt Quick/C++ application is compiled to WebAssembly so the browser build can be tested on devices such as Chromebooks.
- Browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing. The standalone Linux desktop remains the primary product.

Browser hosting, deployment, storage, and performance work remain open. These choices do not replace the confirmed Linux product direction.

## 4.4 Keyboard-only interaction

**CONFIRMED**

The game is keyboard-only. The player should not need a mouse to fly, navigate, select routes, plot trajectories, use menus, manage equipment, or interact with the interface.

The exact key map may be configurable, but all core interactions must be achievable by keyboard.

---

# 5. Orbital playfield and flight model

## 5.1 Camera and playfield

**CONFIRMED**

- The game uses a 2D top-down orbital map.
- Earth is central to the main playfield.
- The satellite visibly travels around Earth.
- Orbital paths are represented visually.
- The player can select or plot routes to change orbital paths, including lower and higher Earth orbits.

**NOT THE INTENDED DESIGN**

The game is not the proposed top-down scrolling environment in which the satellite stays near the bottom of the screen while debris scrolls toward it. The user's clarification was that the satellite is flying around Earth, following orbital paths.

A behind-the-satellite perspective was also not selected.

## 5.2 Flight controls

**CONFIRMED**

- **A/D** steer left and right.
- **H/L** were accepted as an alternative left/right layout.
- The satellite continues along its current orbital motion; the player is not manually accelerating forward with W.
- **W/S are not normal flight controls.**
- Lateral steering is distinct from changing orbital altitude.
- Changing orbital paths is handled through route selection or manual trajectory plotting.

**CONFIRMED DIRECTION / DETAILS OPEN**

Arrow-key support was requested as an alternative layout selectable when the game is configured/downloaded. The exact settings interface and whether key bindings can be changed later are open.

## 5.3 Hybrid orbital simulation

**CONFIRMED — LATER PROJECT DECISION**

Orbit Janitor uses a **hybrid orbital simulation** approach.

The intended model combines:
1. **Orbital motion:** The satellite follows recognisable orbital paths around Earth.
2. **Local flight control:** The player has responsive lateral steering and the satellite retains inertia/velocity.
3. **Orbital transfers:** Changing orbit is a deliberate manoeuvre. The transfer is simulated continuously rather than instantly moving the satellite to a different orbit.

The simulation should have enough physical logic to make orbital paths, transfers, inertia, mass, thrust, and fuel meaningful, but it should remain understandable and arcade-oriented.

The user's description of the desired feel was: "more arcade with physics writing on it and some inertia physics."

**NOT THE INTENDED DESIGN**
- Do not make it a full professional orbital mechanics simulator.
- Do not make orbital transfers a teleport or a simple instantaneous switch between circular tracks.
- Do not turn ordinary flight into free four-direction movement unrelated to the orbital path.

**UNRESOLVED**
The coordinate system and units are now confirmed: Earth-centred 2D coordinates, kilometres, and seconds. The initial core uses simplified Newtonian point-mass gravity and thrust acceleration. The initial velocity-Verlet integrator is implemented and requires further validation against gameplay scenarios. The transfer solver, steering model, and permissible gameplay simplifications remain subject to testing and further design.

## 5.4 Orbital transfers and route execution

**CONFIRMED**

A route selection must represent a real change of orbital path. Selecting a route is not itself teleportation. Once committed, the satellite carries out the transfer.

The player should be able to see the current orbital path and potential alternative paths. A selected route is visually emphasised.

The later project decision confirms that transfers should be continuous and physically simulated.

---

# 6. Navigation systems

There are two distinct navigation methods. Both are part of the intended game.

## 6.1 Computer-generated recommendations

**CONFIRMED**

The flight computer can generate and recommend orbital paths. These routes may offer different salvage opportunities and risks.

The player can browse the available recommendations, inspect the selected route, and decide whether to commit.

The recommendations are intended to make route choice a gamble:
- A route with more salvage may be more dangerous.
- A safer route may offer less valuable salvage.
- The flight computer's estimates depend on CPU capability and condition.
- The estimates can be wrong.
- The player makes the final decision.

**CONFIRMED DIRECTION / DETAILS OPEN**

The selected path is visually emphasised by becoming thicker and brighter/colourful. Other paths are shown as thin dotted lines.

**UNRESOLVED**
The exact key combination for cycling through generated routes was discussed but not conclusively locked. Shift + left/right was proposed; the user initially floated Shift or Alt + arrows. Do not hard-code a modifier as final until confirmed.

## 6.2 Manual trajectory plotting

**CONFIRMED**

The manual plotting interaction is:

1. Press **P** to enter plotting mode.
2. Use **W/A/D** to move the plotting cursor.
3. Press **Enter** to place a waypoint.
4. Repeat to create a route from multiple points.
5. Press **Enter twice** to finalise and commit the plotted trajectory.

The plotted route may be curved. The user explicitly suggested that the line connecting points could be curved.

While placing waypoints, the flight computer calculates the fuel required by the proposed route. Fuel is limited by the satellite's available fuel tanks.

The player must leave enough fuel margin for manoeuvring and avoiding debris. A route that uses too much fuel can leave the satellite unable to respond to later hazards or return safely.

**CONFIRMED DIRECTION / DETAILS OPEN**
The computer's planning capability may limit how many points or how complex a route can be. The user liked the idea of limitations and accepted fuel being calculated as points are placed. No final waypoint limit or CPU-to-waypoint rule was selected.

**UNRESOLVED**
- Whether Enter twice means two consecutive presses after the final waypoint, or a distinct confirmation stage with a preview.
- How the cursor maps to orbital altitude and transfer parameters.
- Whether points snap to valid orbital states.
- Whether the player can remove or edit previously placed points.
- How the game handles an impossible route or one that intersects a hazard.
- Whether the route is a spline, another curve, or a physically computed trajectory.

## 6.3 Fuel and manoeuvre reserve

**CONFIRMED**

- Fuel is physically limited by the fuel available in the satellite's tanks.
- The computer estimates fuel expenditure during manual route plotting.
- The player must consider fuel reserve, not just the nominal cost of reaching a destination.
- Insufficient reserve can make debris avoidance difficult or leave the satellite stranded.

Exact fuel units, consumption rates, reserve warnings, and emergency manoeuvre rules are unresolved.


## 6.4 Transfer travel-time pacing

**CONFIRMED DIRECTION / DETAILS OPEN**

- Transfers are simulated journeys, not instantaneous orbit changes.
- Longer physical transfers must take longer in real time than shorter transfers.
- Simulation time is accelerated so the player does not wait through long periods of uneventful travel.
- A transfer should take no more than approximately one to two minutes in real time.
- The pacing is player-customisable.

The initial implementation uses a default maximum of 120 real seconds, a default minimum of 5 seconds, and a configurable reference transfer duration. Players may lower the maximum, but it cannot exceed 120 seconds. The mapping is monotonic and approaches the configured maximum as physical transfer duration increases.

The exact UI control and final balance curve remain open to playtesting. This pacing rule does not change the underlying orbital equations or fixed simulation timestep.

---

# 7. Salvage and collection

## 7.1 Standard collection

**CONFIRMED**

The standard collection mode is mostly passive:
- Collection scoops are installed on the satellite.
- Debris entering the scoop's capture envelope is generally collected automatically.
- Scoop equipment affects collection capability.

The central activity is intercepting and recovering debris, not shooting it.

Exact scoop geometry, capture probability, storage capacity, and collection animation are unresolved.

## 7.2 Hard mode: active crab-claw scoops

**CONFIRMED**

A hard mode uses active, crab-claw-style collection scoops. The player must time the scoop action as debris passes.

The hard collection mode is selectable from the beginning. It is not an unlockable mode that only becomes available after completing normal play.

**UNRESOLVED**
The exact activation key, timing window, number of scoop types, and whether this mode changes anything beyond collection are not specified.

## 7.3 Large debris and multi-pass recovery

**CONFIRMED**

Large debris requires multiple passes to recover. A single pass does not instantly dismantle a large object.

The player returns to the object over multiple orbital passes and gradually recovers its usable materials or components. The object remains a hazard during the operation.

The exact number of passes, salvage progress per pass, and object behaviour are unresolved.

## 7.4 Risk and reward

**CONFIRMED DIRECTION**

The player is encouraged to weigh salvage value against danger. The flight computer may identify routes with better salvage concentrations, but those routes can be more dangerous.

No exact risk formula, spawn rate, reward table, or balancing values have been decided.

---

# 8. Satellite components, condition, and resources

## 8.1 Confirmed component families

**CONFIRMED**

The satellite component set discussed by the user includes:

| Component | Confirmed role / design intent |
|---|---|
| CPU / flight computer | Determines the quality of scanning, route analysis, and recovery-location estimates. |
| Battery | Stores electrical energy. |
| Solar panels | Generate electrical power and support battery charging. |
| Insulation | Protects components against damage. |
| Thruster | Provides manoeuvring force for flight and transfers. |
| Fuel banks | Store fuel and determine available fuel capacity. |
| Collection scoops | Recover debris and determine collection capability. |

The exact number of component slots, mounting rules, and whether every satellite must contain at least one of each type are not decided.

## 8.2 Rarity, quality, and condition

**CONFIRMED**

These are three separate component properties:

- **Rarity:** How difficult the component is to find.
- **Quality:** The component's inherent performance or capability.
- **Condition:** The component's current physical state.

A rare component can be badly damaged. Repairing it restores condition; it does not change its inherent quality.

Do not merge rarity, quality, and condition into one tier or one percentage.

Exact rarity categories, quality scales, condition degradation, and repair curves remain unresolved.

## 8.3 Mass and performance

**CONFIRMED DIRECTION**

Component mass matters. The existing prototype discussion identified that adding components increases satellite mass and reduces acceleration for a given thrust. The later hybrid simulation decision retains meaningful inertia and thrust.

The final game should preserve meaningful trade-offs between equipment, mass, thrust, fuel, power, and collection.

**UNRESOLVED**
Exact mass values, acceleration calculations, component performance curves, and whether every component family has a mass penalty have not been specified.

## 8.4 Repair and replacement

**CONFIRMED**

- The right-side information panel should show the condition/health of all installed components when no route is selected.
- It should show warnings such as `SOLAR PANEL 1 - DAMAGED`.
- Repair actions should be available when the player has the required metal/materials.
- Recovered components can be used to replace or improve existing components.
- Repair restores condition; it does not upgrade inherent quality.

The user also described the flight computer identifying a route to find the materials needed for a repair, if the CPU is capable enough.

**UNRESOLVED**
- Exact repair materials and quantities.
- Whether repairs can be performed during flight, only at the station, or both.
- Whether repairs consume time or power.
- Whether all component types can be repaired.
- Whether a component can be repaired while installed.
- Exact upgrade/replacement interface.

## 8.5 Satellite construction and hangar

**CONFIRMED**

- Recovered components and materials can be used to construct new satellites.
- The player can own multiple satellites in a hangar.
- The player chooses which satellite to use for an expedition.
- Only one expedition/run is active at a time.

The user selected the hangar approach for additional satellites, with fleet-style independent operations left as a possible future expansion or something that might make sense at larger scale or on another planet.

**CONFIRMED DIRECTION / DETAILS OPEN**
The user was interested in fleet expansion later, but did not confirm independent satellites performing autonomous salvage operations as a launch requirement.

**UNRESOLVED**
- Exact construction recipes.
- Whether construction uses fixed slots or flexible component combinations.
- Whether all component families are required.
- How satellite size and compatibility work.
- Whether satellites can be dismantled.
- Whether multiple satellites can be deployed in later campaign stages.

---

# 9. Failure, recovery, and persistence

These systems must be kept distinct. The game has satellite/expedition failure and campaign/base failure; they are not the same event.

## 9.1 Satellite/expedition failure

**CONFIRMED**

The user's initial failure conditions for the active satellite were:
- Running out of fuel.
- All installed components falling below 10% condition.

The later clarification established that this does **not** automatically mean the whole campaign is over. A disabled/lost satellite becomes debris.

The exact interpretation of "all components below 10%" should be preserved: the conversation did not say that one component falling below 10% ends the expedition. It referred to all components.

**UNRESOLVED**
Whether fuel exhaustion and the all-components-below-10% condition are the only ways to disable a satellite, or whether collision/other catastrophic events can also disable it.

## 9.2 Lost satellites become debris

**CONFIRMED**

A disabled or lost satellite is not automatically returned to the base. It becomes another piece of orbital debris. Its location is uncertain.

The player must launch another satellite and return to the area to search for it. Recovery requires repeated passes. Some materials or components may be lost depending on how far the player must travel and the circumstances of recovery.

The satellite is a salvage target, not a guaranteed rescue marker.

## 9.3 CPU-dependent recovery estimates

**CONFIRMED**

The user explicitly distinguished:
- A poor/dumb CPU: shows the satellite's last known location.
- A capable/smart CPU: uses Newtonian physics to estimate the likely area in which the debris has moved.

This is an important gameplay consequence of CPU quality. Better hardware helps the player find expensive lost equipment.

The exact accuracy model, search-area size, drift calculation, and recovery interface remain unresolved.

## 9.4 Quitting during an expedition

**CONFIRMED**

The player must return to the orbital base and dock before leaving if they want to preserve the active expedition.

If the player quits the application while away from the base:
- The active satellite is lost.
- The active expedition is lost.
- The player does not resume at the exact point where they quit.
- The last valid station save remains the campaign recovery point.

This is intentional. Quitting during an expedition is not a free save or pause feature.

Quitting from the station menu is a normal application-exit action and is not itself campaign failure.

## 9.5 Docking and station menu

**CONFIRMED**

When the player reaches and docks with the orbital station:
- The active flight session ends.
- The game transitions to a station menu.
- There is no playable station interior.
- There is no walking around the station or operating machinery in a station level.

The station is represented through menus.

The user explicitly named these station-menu options:
- Hangar.
- Achievements.
- Easter eggs.
- Quit.
- Save.
- New run.

Other management functions such as repair, construction, satellite selection, and preparation were discussed earlier and fit the menu-based structure, but their exact placement and menu hierarchy are not final.

**UNRESOLVED**
The conversation does not conclusively establish whether docking automatically saves, or whether the player must select **Save** after docking. The menu explicitly includes a Save option. Do not silently assume auto-save.

## 9.6 Persistent campaign

**CONFIRMED**

The user selected persistent progression with elements of a larger campaign narrative. There is one active run/expedition at a time.

Returning to the station and saving preserves campaign progress. The player builds on previous expeditions rather than treating every expedition as an entirely independent score-only run.

The exact save format, number of save slots, campaign reset rules, and distinction between "New run" and "New expedition" remain unresolved.

---

# 10. Orbital base and campaign failure

## 10.1 Nature of the base

**CONFIRMED**

The orbital base is an abandoned orbital maintenance station. It is the player's home point, docking location, and persistent campaign anchor.

The user explicitly clarified that the base is effectively a **datacentre**. It is not merely a menu theme or a safe room: it is infrastructure that must be maintained.

The base needs power, and solar panels are specifically part of that power requirement.

## 10.2 Base maintenance

**CONFIRMED DIRECTION / DETAILS OPEN**

The player must maintain the orbital base's power and essential infrastructure. Failure to maintain the base can cause **campaign failure**.

The base's solar panels are important to its continued power supply.

**UNRESOLVED**
The conversation does not define:
- The full list of base systems.
- Whether base power is stored in batteries.
- Whether the base has separate power consumers.
- Whether it has independent component condition values.
- Whether the base needs fuel, cooling, communications, computing hardware, or other resources.
- How quickly its systems degrade.
- What thresholds trigger warnings or failure.
- Whether the player can repair or expand the base.
- Whether the base consumes resources while the player is away.
- Whether base time advances while the application is closed.

Do not add a full station-management simulator without a later decision. The user explicitly said the station itself has no gameplay; base maintenance is a campaign system accessed through menus unless later clarified.

## 10.3 Campaign failure

**CONFIRMED**

Campaign failure occurs when the player fails to maintain the orbital base's power and essential operation. This is distinct from losing an expedition satellite.

A satellite can be lost and potentially salvaged without ending the campaign. The base becoming unsustainable is the campaign-level failure condition.

The exact failure thresholds and recovery opportunities are unresolved.

## 10.4 Commercial infrastructure and Starlink at the base

**PROPOSED / OPEN**

The user suggested that the base could have Starlink or commercial orbital infrastructure and compared it to the Buy N Large megastore concept in WALL-E. This is a promising visual/world-building idea, but the exact base implementation is not confirmed.

Starlink itself as a humorous Easter-egg subject is confirmed; a specific Starlink installation on the base is not.

---

# 11. Interface and visual design

## 11.1 Window and playfield layout

**CONFIRMED**

The application window is rectangular. The actual orbital game playfield is approximately square.

A tall, fixed information panel occupies the right-hand side of the application. Very thin grey lines separate the playfield and information panel.

The intended layout is therefore:
- Left: approximately square 2D orbital playfield.
- Right: persistent tall vertical information panel.

Exact pixel dimensions, minimum window size, scaling rules, and responsive behaviour are unresolved.

## 11.2 Right-hand information panel

**CONFIRMED**

The right-hand panel changes according to the current context.

### No route selected

It displays:
- Health/condition of all components on the active satellite.
- Warnings for damaged components, such as `SOLAR PANEL 1 - DAMAGED`.
- Repair actions when the player has the required metal/materials.
- Flight-computer recommendations.
- Potentially, a route recommendation to locate missing repair materials when the CPU is capable enough.

### Route selected

It displays information about the selected trajectory, including the computer's estimates of:
- Salvage opportunity/value.
- Danger or collision risk.
- Fuel expenditure.
- Prediction confidence/accuracy.

The exact arrangement, labels, and data visualisation are unresolved.

## 11.3 Visual style

**CONFIRMED**

- Dark mode is mandatory.
- There is no light-mode option.
- JetBrains Mono is the intended typeface.
- The visual language is terminal-inspired.
- The game should have an 8-bit/retro aesthetic.
- Thin grey separator lines are a defining part of the layout.

**CONFIRMED DIRECTION / DETAILS OPEN**

The user suggested CRT flicker or scanline effects, particularly if the Retro 82 Omarchy theme is active. This is a possible visual treatment, not a mandatory effect. If implemented, it must not make the interface difficult to read.

**PROPOSED ONLY**
Specific accent colours, exact black/charcoal values, pixel-art asset requirements, animation timings, and mandatory CRT effects were suggested or inferred in earlier assistant text. They are not locked.

## 11.4 Notifications

**CONFIRMED DIRECTION**

Compact Herdr-style toasts should appear as part of the game interface. They should convey flight-computer messages without requiring a modal dialog.

The exact placement, duration, stacking behaviour, and whether the player can review dismissed messages are unresolved.

---

# 12. Difficulty, achievements, and progression

## 12.1 Collection difficulty

**CONFIRMED**

- Standard mode: mostly passive collection scoops.
- Hard mode: active crab-claw scoops requiring timing.
- Hard mode is available from the beginning.

Do not reinterpret hard mode as an unlockable reward.

Whether the game has other independent difficulty settings is unresolved.

## 12.2 Achievements and discoveries

**CONFIRMED**

Achievements and Easter eggs are intended features. The station menu includes access to achievements and Easter eggs.

The game should reward exploration and unusual discoveries, not only raw salvage quantity.

The exact achievement list, unlock conditions, and rewards are unresolved.

## 12.3 Broad progression

**CONFIRMED DIRECTION**

The intended progression includes:
1. Starting in Earth orbit with a maintenance satellite.
2. Recovering debris and components.
3. Repairing and improving satellites.
4. Returning to the orbital base to preserve progress.
5. Building or selecting better satellites from the hangar.
6. Exploring more challenging or valuable orbital regions.
7. Maintaining the orbital base.
8. Discovering the Titan transmission thread.
9. Preparing for long-distance travel and reaching Titan.

Mars is a possible optional destination or expedition. The exact order, gates, and progression economy are unresolved.

---

# 13. Existing repository: historical baseline only

Repository: `grepm/orbit`  
GitHub: https://github.com/grepm/orbit

The earlier review described these files:

| File | Role described in the earlier review |
|---|---|
| `README.md` | Project overview, controls, and installation |
| `DESIGN.md` | Earlier gameplay vision and roadmap |
| `GameView.qml` | Game display, Canvas rendering, HUD, keyboard controls, and timer |
| `OrbitModel.js` | Simulation/game rules, physics, debris, salvage, components, damage, assembly |
| `Panel.qml` | Quickshell panel/window and lifecycle |
| `BarWidget.qml` | Omarchy bar integration |
| `manifest.json` | Omarchy plugin registration |

The earlier code review reported prototype mechanics including:
- 2D gravity and inertial movement.
- Keyboard thrust/counter-thrust.
- Fuel and battery management.
- Debris and salvage.
- Component condition, mass, and rarity.
- Collision damage and hull health.
- Satellite assembly.
- An Earth-to-Mars transfer.

These are **historical prototype observations**, not automatic design requirements. Some of the original movement model differs from the confirmed orbital-navigation design. Existing code should be evaluated against this document rather than treated as the authority on intended gameplay.

The old repository was Quickshell/Omarchy-oriented. The final product direction is standalone-first, with optional Omarchy integration later.

Before any implementation work:
- Inspect the current repository and branch.
- Re-read the current source files.
- Identify which existing systems are reusable.
- Identify which prototype mechanics conflict with the confirmed design.
- Do not assume the previous code review is still current.

No gameplay implementation change is authorised by this document alone.

---

# 14. Confirmed decisions register

This section is the short-form authority for the current design baseline.

| ID | Confirmed decision |
|---|---|
| D-001 | Working title is Orbit Janitor. |
| D-002 | The primary product is a standalone Linux desktop game. |
| D-003 | Arch Linux/AUR is an intended distribution target. |
| D-004 | Omarchy compatibility is desired, but the game must not require Omarchy or Quickshell. |
| D-005 | An optional Quickshell integration may be considered later. |
| D-006 | The game is keyboard-only. |
| D-007 | The main playfield is a 2D top-down orbital map with Earth central. |
| D-008 | The satellite flies around Earth along an orbital trajectory. |
| D-009 | The player can change orbital paths, including lower and higher Earth orbits. |
| D-010 | A hybrid orbital simulation is the confirmed physics direction. |
| D-011 | Orbital transfers are continuous simulated manoeuvres, not teleports. |
| D-012 | The desired physics feel is arcade-oriented, with recognisable orbital mechanics and inertia. |
| D-013 | A/D and H/L are left/right steering layouts. |
| D-014 | W/S are not normal flight controls. |
| D-015 | Arrow-key flight controls may be selectable as an alternative layout. |
| D-016 | Both computer-generated route recommendations and manual plotting are wanted. |
| D-017 | The player, not the flight computer, decides whether to commit to a recommended route. |
| D-018 | The flight computer's estimates are imperfect and depend on CPU capability/condition. |
| D-019 | P enters manual plotting mode. |
| D-020 | W/A/D move the plotting cursor. |
| D-021 | Enter places a waypoint. |
| D-022 | Enter twice finalises and commits the plotted route. |
| D-023 | Fuel expenditure is calculated as waypoints are placed. |
| D-024 | The player must retain fuel margin for manoeuvring and debris avoidance. |
| D-025 | Standard collection is mostly passive. |
| D-026 | Hard mode uses active crab-claw scoops and timing. |
| D-027 | Hard mode is available from the beginning. |
| D-028 | Large debris requires multiple passes to salvage. |
| D-029 | Component rarity, quality, and condition are independent properties. |
| D-030 | The component families include CPU, battery, solar panels, insulation, thruster, fuel banks, and collection scoops. |
| D-031 | Components have meaningful mass/performance implications. |
| D-032 | The right panel shows component condition and damage warnings when no route is selected. |
| D-033 | Repair actions are available when the player has required metal/materials. |
| D-034 | CPU capability can help identify routes to obtain needed repair materials. |
| D-035 | Recovered parts/materials can be used to build new satellites. |
| D-036 | The player can own multiple satellites in a hangar. |
| D-037 | Only one expedition/run is active at a time. |
| D-038 | A disabled/lost satellite becomes debris and is not automatically returned to base. |
| D-039 | Recovering a lost satellite requires another expedition and repeated search/passes. |
| D-040 | Some lost satellite materials/components may be unrecoverable. |
| D-041 | A poor CPU may only show the last known location of a lost satellite. |
| D-042 | A capable CPU can use Newtonian physics to estimate the likely recovery area. |
| D-043 | The orbital station is a menu hub, not a playable/walkable level. |
| D-044 | Docking ends flight and opens the station menu. |
| D-045 | The station menu includes Hangar, Achievements, Easter Eggs, Quit, Save, and New Run. |
| D-046 | The player must return to the base and save to preserve expedition progress. |
| D-047 | Quitting during an undocked expedition loses the active satellite and expedition. |
| D-048 | The last station save is the campaign recovery point. |
| D-049 | Satellite/expedition failure is distinct from campaign failure. |
| D-050 | The orbital base is an abandoned maintenance station and datacentre. |
| D-051 | The orbital base requires maintained power, including solar panels. |
| D-052 | Campaign failure occurs if the orbital base is not maintained and becomes unsustainable. |
| D-053 | The UI is a rectangular desktop window with an approximately square playfield and a tall fixed RHS panel. |
| D-054 | Thin grey dividing lines are part of the visual design. |
| D-055 | Dark mode is mandatory; no light-mode option. |
| D-056 | JetBrains Mono is the intended font. |
| D-057 | The visual style is terminal-like and 8-bit/retro. |
| D-058 | CRT flicker/scanlines are a possible theme-dependent effect, not a mandatory requirement. |
| D-059 | The flight computer is irritated, sharp, sarcastic, occasionally hostile, and not corny. |
| D-060 | The computer's character development is gradual and understated. |
| D-061 | The game includes humorous/nerdy Easter eggs, including Starlink-related humour. |
| D-062 | Mars is a possible destination/expedition, not the location of the Titan colony. |
| D-063 | A teenager on a human colony on Titan is part of the transmission/endgame thread. |
| D-064 | The long-term objective is to reach Titan and make contact. |
| D-065 | The game has persistent progression and a larger campaign thread. |
| D-066 | The current desktop implementation uses Qt 6 / Qt Quick, QML presentation, a C++20 simulation core, and CMake. This technical architecture was approved on 28 December 2026. |
| D-067 | The C++ simulation core must remain independent of Qt and platform APIs where practical, preserving the same core for the desktop application and the desired browser build. |
| D-068 | Orbital motion uses an Earth-centred 2D coordinate system with kilometres and seconds, simplified Newtonian gravity, and thrust-driven acceleration. Approved 28 December 2026. |
| D-069 | Orbital transfers are simulated journeys with accelerated, player-customisable real-time pacing. Longer physical transfers take longer in real time; the default cap is 120 seconds and players may lower it. Approved 28 December 2026. |
| D-070 | A playable browser build is a desired delivery outcome for now because Arch Linux is not available for testing. The standalone Linux desktop remains the primary product. Confirmed 29 December 2026. |

---

# 15. Proposals that must not be mistaken for confirmed requirements

The following ideas appeared in assistant messages or were discussed tentatively. They may be revisited, but they are not locked. The current Qt/C++ implementation architecture is no longer a proposal; it is recorded in the confirmed decisions register.

1. **A particular project directory structure or domain-model class list.** The repository has an initial layout, but the final domain model remains open.
2. **A specific Omarchy theme file path or palette-reading implementation.** Verify current Omarchy documentation before using.
3. **A specific Shift + arrow or Alt + arrow combination for generated route selection.** The modifier was not conclusively selected.
4. **A precise CPU tier system or numerical accuracy scale.** No tiers or values were approved.
5. **A fixed maximum number of manual waypoints based on CPU.** The rule is not set.
6. **A specific spline/curve algorithm for manually plotted paths.** Implementation is open.
7. **A fixed list of base subsystems beyond the confirmed power/solar requirement.** Batteries, cooling, communications, life support, and similar systems are not confirmed.
8. **Automatic saving immediately upon docking.** Auto-save behaviour remains unresolved.
9. **Independent autonomous fleet operations.** A possible later expansion, not a confirmed first-release feature.
10. **A specific construction recipe or mandatory one-of-each component rule.** The future construction system is not locked to one recipe.
11. **Exact repair costs, quantities, or field-repair rules.** Not decided.
12. **Exact visual palette, accent colours, scanline intensity, flicker rate, or pixel-art pipeline.** Not decided.
13. **Exact narrative explanation for humanity's disappearance.** Not decided.
14. **Exact identity, dialogue, or backstory of the teenager on Titan.** Not decided.
15. **A mandatory Mars progression stage.** Mars's role in the campaign is open.
16. **A specific post-Titan free-roam or post-game mode.** Post-ending structure is open.
17. **A particular campaign/base degradation rate, failure timer, or recovery grace period.** Not decided.
18. **A particular save-slot count, autosave system, or campaign reset policy.** Not decided.
19. **A specific browser hosting or public deployment plan.** Browser gameplay is desired for now (D-070), but public hosting, automatic deployment, and a long-term browser release commitment remain open.

# 16. Explicitly ruled out or clarified approaches

These points prevent recurring misunderstandings.

1. **Not a scrolling forward-flight game.** The player is flying around Earth on orbital paths.
2. **Not a four-direction free-flight game.** Normal movement is lateral steering relative to orbital motion; orbit changes use navigation/transfer systems.
3. **Not a mouse-driven game.** The interaction model is keyboard-only.
4. **Not a playable station interior.** Docking opens a menu. There is no station walking or station-level gameplay.
5. **Not a Quickshell-only widget.** The primary product is a standalone application.
6. **Not a full orbital mechanics simulator.** The physics are hybrid and arcade-oriented.
7. **Not a teleport-based orbit selector.** Transfers are continuous simulated manoeuvres.
8. **Not an auto-committing flight computer.** It recommends; the player decides.
9. **Not a cheerful or corny AI companion.** The computer is irritated, sharp, and sometimes hostile.
10. **Not campaign failure every time a satellite is lost.** Satellite loss and base/campaign failure are separate.
11. **Not a free save-anywhere game.** The player must return to the base to save. Quitting mid-expedition loses the satellite and expedition.
12. **Titan, not Mars, is the location of the surviving human colony.**

---

# 17. Unresolved design questions

These questions are intentionally left open. They should be answered collaboratively before the relevant systems are implemented.

## 17.1 Base and campaign
- What exact systems must the base maintain beyond solar power?
- Does the base store power in batteries?
- How is base power generated, consumed, and displayed?
- Does the base degrade over time?
- Does time advance while the player is away or while the game is closed?
- What warnings occur before campaign failure?
- Is there an emergency recovery period?- Can the player upgrade or expand the base?
- Does docking automatically save, or must Save be selected?

## 17.2 Flight and physics
- What coordinate system and units are used?
- How is local lateral steering represented in an orbital frame?
- What are the exact rules for thrust, inertia, and fuel use?
- How are transfer trajectories calculated and executed?
- How does the player see current orbital parameters?
- What player-facing control should expose transfer pacing preferences?
- How does the game handle a physically invalid route?
- Can the player abort a transfer?
- What happens if the player has too little fuel to complete a transfer?

## 17.3 Navigation controls
- Which modifier cycles generated routes: Shift, Alt, or another key?
- What exact keys cancel or exit route selection?
- How are routes numbered or labelled?
- How many generated recommendations are shown at once?
- Can the player edit a waypoint after placing it?
- Can waypoints be removed?
- What happens when the player confirms an invalid route?
- Does CPU capability limit waypoint count, route complexity, or neither?

## 17.4 Salvage
- What is the capture envelope for each scoop?
- Is cargo capacity limited?
- Are all recovered objects automatically collected?
- How does the player distinguish a component from raw material?
- How many passes does a large object require?
- Can large objects break apart or drift during salvage?
- How are salvage risks and rewards calculated?

## 17.5 Components and construction
- How many slots does a satellite have?
- Are there size or compatibility constraints?
- What are the quality levels and rarity categories?
- What determines component condition loss?
- Which repairs can be done in flight?
- What exact materials are needed for repairs and construction?
- Can a satellite be dismantled?
- Is construction flexible or recipe-based?
- What is the relationship between fuel-bank size, fuel mass, and total satellite mass?

## 17.6 Failure and recovery
- Are fuel exhaustion and all components below 10% the only satellite-failure conditions?
- What other collision or system failures can disable a satellite?
- How long can a lost satellite remain recoverable?
- What determines which components/materials are lost?
- Does recovery salvage the entire satellite or only remaining parts?
- Can a lost satellite collide with other debris or the base?
- What happens to cargo aboard a satellite that is lost?

## 17.7 Narrative and progression
- Why has humanity disappeared or become unreachable?
- Why and when was the Titan colony established?
- Who is the teenager transmitting from Titan?
- How does the flight computer change as the player discovers more?
- Is Mars optional, gated, or part of a specific route?
- What exactly happens when Titan is reached?
- Can the player continue after the main contact event?

## 17.8 UI, presentation, and platform
- Exact application window dimensions and resizing behaviour.
- Exact playfield dimensions and panel width.
- Exact colour palette and theme fallback.
- Whether CRT effects are enabled by default for Retro 82.
- Whether other Omarchy themes change only accents or additional styling.
- Whether the browser build remains a target after Arch Linux testing becomes available.
- Browser hosting, deployment, storage, performance, and public access rules for the desired browser build.
- Desktop packaging details.
- Whether an optional Quickshell plugin is ever worth maintaining.

---

# 18. Implementation guardrails

These are design constraints for future development, not a complete technical architecture.

1. Preserve the confirmed gameplay model. Do not let the old prototype's free-flight controls dictate the final game.
2. Keep orbital simulation, salvage rules, satellite systems, campaign state, and presentation conceptually separable so that each can be reasoned about and tested.
3. Treat orbital transfers as simulated movement, not a UI-only orbit switch.
4. Keep generated route recommendations and manual plotting as distinct supported workflows.
5. Make fuel estimates visible before commitment and preserve the importance of emergency reserve.
6. Make CPU quality matter through information accuracy, not merely a larger abstract stat.
7. Preserve the distinction between rarity, quality, and condition in data models and UI.
8. Preserve the distinction between satellite failure and campaign/base failure.
9. Treat the orbital base as a critical maintained datacentre, but do not invent unapproved subsystems.
10. Keep station interaction menu-based. Do not build a walkable station level.
11. Make every core interaction keyboard-accessible.
12. Keep the flight computer's voice useful and characterful without making messages obstructive.
13. Do not require Omarchy, Quickshell, Aether, or Herdr for the standalone game.
14. Verify current repository state and current technical documentation before choosing implementation details.
15. Keep the C++ simulation core independent of Qt and platform APIs where practical, so the standalone desktop application and the desired browser build share the same game rules. Browser gameplay is a desired delivery outcome for now (D-070); public hosting still needs explicit approval.
16. Do not implement unresolved gameplay systems until the relevant design decisions are sufficiently specified.

---

# 19. Collaboration and change-control rules

For future design and implementation work:

- Treat this document as the current design baseline.
- Do not ask the user to repeat decisions already recorded here.
- When proposing a new feature, label it as a proposal until the user approves it.
- When the user chooses an option, update the relevant section and the decision register.
- If a later decision changes an earlier one, record the change and update the affected sections rather than leaving contradictions.
- Do not convert an assistant recommendation into a confirmed requirement.
- Ask one focused question at a time when a missing decision blocks progress.
- Preserve the user's creative control. The assistant may analyse trade-offs and recommend options, but should not silently decide unresolved game design.
- Before coding, inspect `grepm/orbit` as it exists at that time and consult current documentation for the chosen framework and packaging approach.
- Do not claim repository changes, commits, or tests unless they have actually been completed and verified.

---

# 20. Change log

## 29 December 2026 — Browser delivery correction

- Confirmed that browser gameplay is a desired delivery outcome for now because Arch Linux is not available for testing (D-070).
- Clarified that the browser build uses the same Qt Quick/C++ application and does not replace the standalone Linux primary product.
- Moved the desktop technology architecture from the proposal list into the confirmed decisions register (D-066 to D-069).

## 28 December 2026 — Consolidation and clarification

- Consolidated the user's full ideation conversation into a standalone specification.
- Separated direct user decisions from assistant suggestions and unresolved implementation details.
- Clarified that the game is a 2D orbital map centred on Earth, not a scrolling forward-flight game.
- Recorded both generated route recommendations and manual waypoint plotting.
- Recorded the keyboard-only interaction requirement.
- Recorded the passive standard scoop mode and active crab-claw hard mode.
- Distinguished satellite failure, recovery, quitting without docking, and campaign/base failure.
- Clarified that the orbital station is a menu hub, not a playable level.
- Recorded the orbital base as a datacentre that requires maintained power and solar panels.
- Recorded Titan as the endgame colony and Mars as a separate possible destination.
- Added the later confirmed hybrid orbital simulation decision.
- Confirmed the Qt 6 / Qt Quick, QML, C++20, and CMake desktop implementation architecture.
- Recorded the browser edition as an open proposal at that time; this was superseded by the 29 December 2026 correction.
- No gameplay code changes are implied by this document.
