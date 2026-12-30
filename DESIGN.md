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

**OWNER FEEDBACK — 29 December 2026:** The owner reports that time progression in the current browser prototype feels too slow and would prefer faster time acceleration. The 30x coast scale is still a labelled engineering placeholder; final pacing values remain open.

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

## 7.5 Debris motion and pass timing

**CONFIRMED — owner correction, 29 December 2026**

- Debris is stationary or moves in a slower orbit than the satellite. It does not travel with the satellite.
- The satellite passes an object once, then must orbit around again to make another pass.
- The current browser prototype's debris field can keep pace with the satellite. That behaviour is a prototype defect and not the intended rule.
- Lost satellites and their debris follow the same pass-and-return recovery rule.
- The owner reports that current prototype time progression feels too slow. Faster time acceleration is desired; final pacing values remain open.

---

# 8. Satellite components, condition, and resources

## 8.1 Component and system families

**CONFIRMED**

The original satellite component families remain confirmed:

| Component | Confirmed role / design intent |
|---|---|
| CPU / flight computer | Determines the quality of scanning, route analysis, and recovery-location estimates. |
| Battery | Stores electrical energy. |
| Solar panels | Generate electrical power and support battery charging. |
| Insulation | Protects components against damage. |
| Thruster | Provides manoeuvring force for flight and transfers. |
| Fuel banks | Store fuel and determine available fuel capacity. |
| Collection scoops | Recover debris and determine collection capability. |

### 8.1.1 Owner-defined system families (29 December 2026)

**CONFIRMED DIRECTION / DETAILS OPEN**

The owner supplied the following expanded component and system families. The family structure and named members are confirmed direction; exact models, statistics, slot rules, and which members appear in the first playable version remain open.

| Family | Owner-named members | Role / design notes |
|---|---|---|
| Computing and avionics | CPU, flight controller, RAM, storage | CPU sets processing, scan accuracy, route prediction, and recovery-estimate quality. Flight controller handles attitude control, navigation execution, and coordination between systems; it may be distinct from the CPU. RAM is working memory for simultaneous calculations, scans, or route options. Storage holds transmissions, navigation records, discoveries, and data. Potential additions: radar/scanner, communications array, navigation sensor. |
| Power systems | Solar panels, battery, power distribution unit (PDU) | Panels generate power; different models could trade output, mass, and durability. Battery stores electricity. PDU distributes power between components; a damaged PDU could affect multiple systems. |
| Propulsion and fuel | Thrusters, fuel banks, reaction wheels | Thrusters provide manoeuvring force; models could trade thrust, efficiency, mass, and reliability. Fuel banks store propellant; more capacity adds mass but extends expeditions. Reaction wheels control orientation without continuous propellant use and may add a maintenance system. |
| Collection and salvage | Collection scoops, active collection claws, manipulator arm | Scoops capture ordinary debris; configurations could affect envelope, efficiency, and recovered kinds. Active claws are the hard-mode collection equipment and need timed activation. The manipulator arm is a later upgrade direction for large objects, dismantling derelict satellites, and awkward debris. |
| Structure and protection | Structural frame, metal sheeting, insulation, impact shielding | Frame is the foundation; frames could differ in mass, mounting capacity, and durability. Metal sheeting is a structural material and repair/fabrication/reinforcement resource. Insulation protects components from environmental and temperature damage. Impact shielding trades extra mass for reduced collision damage. |
| Connections and infrastructure | Cables, junction boxes, radiators | Cables carry power or data; damaged connections could disable functional equipment. Junction boxes connect and distribute systems and could provide construction connection points. Radiators remove excess heat, potentially important for powerful CPUs and energy-intensive equipment. |

**CONFIRMED — 29 December 2026 (Stage 1 answers)**

- Cables and insulation have a dual role. They can exist as installed systems with condition that can be damaged or protect equipment. They can also be consumed as resources in repair and fabrication recipes.
- Metal sheeting is a consumable resource only. It is used in repair and fabrication and is not classified as an installed component.
- Mounting uses typed slots. Each slot accepts only the compatible type. Frame recipes define their slots.
- The flight controller is a separate installed component and an optional upgrade. The CPU remains the primary computing component.
- The first-version functional set is core flight plus power dependency. Deferred members of the listed families remain planned. Hard mode remains planned as selectable from the start once it is implemented.
- The starting state after New Run is one basic satellite in the hangar. Its exact component list remains open.

**CONFIRMED — 29 December 2026 (Stage 1 second batch)**

- Each frame recipe defines its own typed slots. The frame recipe sets the number and layout of its slots.
- The construction shop presents one frame recipe with a material sub-choice. It does not list each material variant as a separate recipe.
- Cables and insulation exist as installed instances with their own condition, plus loose consumable stock.
- First-version components use minimal role-based statistics: mass, condition, quality, one main role statistic, and power draw where relevant.
- Repairs are performed at the station. A limited emergency in-flight repair is also available.
- Launching an expedition consumes a preparation kit of stored goods. The launch pop-up shows the kit. The kit depends on the launched satellite (third batch).

**CONFIRMED — 29 December 2026 (Stage 1 third batch)**

- First-version component set (core flight and power): structural frame, CPU, thruster, fuel bank, solar panel, battery, power distribution unit (PDU), cables (installed), insulation (installed), and collection scoop.
- Deferred from the first version: flight controller (optional upgrade), RAM, storage, reaction wheels, junction boxes, radiators, impact shielding, active collection claw, and manipulator arm.
- New Run starts with one ready-to-fly basic satellite: the starter frame with every slot filled by the lowest-quality core part, including fitted cables and insulation.
- The first version has one frame recipe: the starter frame, with eight typed slots: 1 propulsion, 1 fuel, 1 computing, 2 power (solar panel and battery), 1 utility (collection scoop), 1 connection (cables), and 1 protection (insulation).
- Emergency in-flight repair is limited to one repair per component per flight. It restores a small condition amount and uses only loose stock carried on board. The frame cannot be repaired in flight.
- Each repair material has a clear repair use: metal sheeting repairs frame/structure damage; scrap or ordinary metal repairs general components; loose cables repair installed cables; loose insulation repairs installed insulation. Smaller amounts give smaller condition increases.
- The preparation kit depends on the launched satellite: a heavier or larger satellite needs a larger kit.

**CONFIRMED — 29 December 2026 (Stage 1 fourth batch)**

- The PDU is a fixed fitting of the starter frame, not a swappable part. The frame keeps eight slots. The ready-to-fly satellite includes the PDU.
- The preparation kit is a base kit plus an extra charge for each filled slot. The launch pop-up shows the base goods and the extra goods per filled slot.
- For a repair, the player chooses a small or a large repair. Each uses the right material in proportion to the condition it restores.
- Component statistics use provisional, realistic placeholder values chosen during implementation. They are clearly labelled as not final and are easy to replace.
- Quality has three provisional levels (low, standard, high). Rarity has three provisional levels (common, uncommon, rare). Names and thresholds can change later.
- The starter frame has two material variants: standard metal and scrap mix. The scrap mix is cheaper and loses condition faster.

**CONFIRMED — 29 December 2026 (Stage 1 fifth batch)**

- Construction recipe contents and amounts use provisional, realistic values for the first playable slice. They are clearly labelled as not final, like the component statistics.
- The scrap-mix frame variant has both effects: a lower maximum condition and higher condition loss per impact than the standard metal frame.
- Emergency in-flight repair applies to any installed part except the frame, including installed cables and insulation. It uses loose stock of the same material.
- The base stays safe in the first playable slice. Base power, upkeep, and failure are not simulated yet; the confirmed base-maintenance direction remains planned. (Sixth batch added a very simple provisional base drain; see D-128.)
- The first version has one automatic save plus one backup snapshot.
- Base storage access uses a larger approach radius than the docking radius. Inside the approach radius, base storage is accessible. At the docking radius, docking happens automatically.

**CONFIRMED — 29 December 2026 (Stage 1 sixth/final batch)**

- Dismantling is allowed at the station with full part recovery: every installed part returns to storage, plus a share of the frame materials (share is a provisional realistic value, not final).
- Station repairs are instant menu actions on an installed component. They have no time or power cost for now. The player chooses small or large.
- Station radius: the owner clarified that when the satellite enters the station radius, it docks automatically, and the cargo transfer panel opens automatically. This supersedes D-119: there is one docking radius, not a larger approach radius.
- Achievements and Easter eggs sit in the main station menu list (Hangar, Construction shop, Achievements, Easter eggs, Launch). The top bar keeps Settings and the Save/Quit/New Run button group.
- A satellite can be saved in the hangar with empty slots, but launch requires all eight slots filled.
- The owner authorised realistic provisional values for all remaining open balance numbers: scrap-mix effects, repair amounts, preparation kit base goods and per-slot charge, docking radius, storage radius, cargo limits, and collision damage. The later nine-object, 65 kg prototype debris field, crossing orbits, fixed yields, and recovered component quality/condition/mass are also D-125 engineering test placeholders, not final salvage rules or balance. All are labelled not final and are easy to replace.
- Debris collisions cause condition loss based on relative speed and a provisional damage value.
- A component that reaches 0% condition is destroyed and must be replaced with another part.
- The owner asked for a very simple provisional base drain in the overnight work: a slow power drain that gives warnings but does not cause failure yet. It is clearly labelled as provisional and replaceable.

**CONFIRMED — 30 December 2026 (owner answers, D-129 to D-132)**

- One collision splits its damage: the frame takes 75% and the installed parts take 25% in total. The installed-part share is split equally across every installed slot part and the fixed PDU; empty slots take no share. The scrap-mix frame's higher impact loss applies to the frame share only. The 75/25 shares are provisional values, not final.
- Condition warnings occur at 80%, 50%, and 30% for the frame and for each installed part separately.
- Section 9.1 failure rule: the satellite is lost when all eight slots and the fixed PDU are below 10% condition. Destroyed parts and empty slots count as below 10%. The frame does not count in this check (the frame has its own 0% loss rule). The check runs continuously while flying, after any condition change. Launch is not refused; the satellite is lost in flight when the check runs.
- A surviving fixed PDU is repaired at the station only; it cannot receive emergency in-flight repair. A destroyed PDU still needs a built spare.
- New Run starter stock, the last-satellite dismantle guard, and the PDU launch requirement are confirmed as implemented.
- Quitting during an active flight marks the active satellite as lost debris and saves that before exit. The next start resumes at the station without the satellite.

**DETAILS OPEN**
- Final values for all provisional balance numbers (statistics, recipes, scrap-mix effects, repair amounts, preparation kit, radii, cargo limits, collision damage shares, base drain).
- Final quality names and thresholds, and final rarity categories.
- Base power, upkeep, and failure rules.
- Which goods can be moved in the cargo transfer panel, and how the station radius is shown on the map.

## 8.2 Rarity, quality, and condition

**CONFIRMED**

These are three separate component properties:

- **Rarity:** How difficult the component is to find.
- **Quality:** The component's inherent performance or capability.
- **Condition:** The component's current physical state.

A rare component can be badly damaged. Repairing it restores condition; it does not change its inherent quality.

Do not merge rarity, quality, and condition into one tier or one percentage.

Three provisional quality levels (low, standard, high) and three provisional rarity levels (common, uncommon, rare) are confirmed for the first version (29 December 2026, Stage 1 fourth batch). Exact quality names, thresholds, final rarity categories, condition degradation, and repair curves remain open.

**CONFIRMED — 29 December 2026 (sixth batch):** A component that reaches 0% condition is destroyed and must be replaced with another part. Debris collisions cause condition loss based on relative speed and a provisional damage value.

**CONFIRMED — 30 December 2026:** One collision splits its damage: the frame takes 75% (with the frame variant's impact multiplier) and installed parts take 25% in total, split equally across every installed slot part and the fixed PDU (D-129). Empty slots take no share. The 75/25 shares are provisional. Condition warnings occur at 80%, 50%, and 30% for the frame and each installed part separately (D-130, section 9.1).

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

**CONFIRMED — 29 December 2026**

- Condition loss is caused by impacts. Degradation as time passes is a much smaller second cause.
- Stored base goods are required for repairs and preparation. A certain amount of stored goods is needed to prepare an expedition.
- Repairs can consume smaller amounts of goods for smaller condition increases.
- Repairs are performed at the station. A limited emergency in-flight repair is also available.
- Emergency in-flight repair is limited to one repair per component per flight. It gives a small condition increase and uses loose stock of the same material carried on board. Any installed slot part except the frame can receive it, including installed cables and insulation. The frame cannot be repaired in flight, and the fixed PDU is repaired at the station only (30 December 2026, D-131).
- Each repair material has a clear repair use: metal sheeting repairs frame/structure damage; scrap or ordinary metal repairs general components; loose cables repair installed cables; loose insulation repairs installed insulation.
- A repair is small or large. The player chooses the size, and the repair uses the right material in proportion to the condition it restores.
- Station repairs are instant menu actions on an installed component. They have no time or power cost for now.
- Debris collisions cause condition loss based on relative speed and a provisional damage value.
- A component that reaches 0% condition is destroyed and must be replaced with another part.
- Collision damage is split: the frame takes 75% (with the scrap-mix multiplier on the frame share only) and installed parts take 25% in total, split equally across every installed slot part and the fixed PDU (30 December 2026, D-129). Empty slots take no share. The shares are provisional.
- A surviving fixed PDU can be repaired at the station only; it cannot receive emergency in-flight repair. When destroyed, it must be replaced with a built spare (30 December 2026, D-131).

**UNRESOLVED**
- Final repair amounts and the condition increase for a small or a large repair (provisional realistic values are allowed).
- Exact upgrade/replacement interface.
- Cables and insulation can be both installed systems and consumables; metal sheeting is consumable only (see 8.1.1). Resolved 29 December 2026.

## 8.5 Satellite construction and hangar

**CONFIRMED**

- Recovered components and materials can be used to construct new satellites.
- The player can own multiple satellites in a hangar. The owner confirmed that hangar capacity is unlimited.
- The player chooses which satellite to use for an expedition.
- Only one expedition/run is active at a time.
- Launch is a simple pop-up window with a launch action. The interface must remain keyboard-accessible; "click launch" does not remove the keyboard-only rule.
- Construction uses fixed recipes. A recipe can require several units of materials or components, and available recipes depend on what is currently in the player's inventory.
- **Construction model (confirmed 29 December 2026):** Construction combines a fixed frame/chassis recipe with player choice of compatible parts mounted in typed slots. Several crafting recipes exist, including alternative material variants for the same frame. For example, a chassis can use scrap metal and ordinary metal instead of ordinary metal alone. The chosen material variant affects how easily the frame loses condition (durability). The owner clarified that "several yk" meant several crafting recipes, not a unit.
- Each frame recipe defines its own typed slots (number and layout).
- The construction shop presents one frame recipe with a material sub-choice.
- First-version components use minimal role-based statistics: mass, condition, quality, one main role statistic, and power draw where relevant.
- The first version has one starter frame recipe with eight typed slots (1 propulsion, 1 fuel, 1 computing, 2 power, 1 utility, 1 connection, 1 protection).
- The starter frame includes a fixed PDU fitting. The PDU does not use a slot and cannot be swapped in the first version.
- The starter frame has two material variants: standard metal and scrap mix. The scrap mix is cheaper and loses condition faster.
- New Run starts with a ready-to-fly basic satellite: every slot filled with the lowest-quality part of the core first-version set.
- Construction recipe contents and amounts use provisional, realistic values for the first playable slice, labelled as not final.
- The scrap-mix frame variant has both effects: a lower maximum condition and higher condition loss per impact than the standard metal variant.
- Dismantling at the station gives full part recovery: every installed part returns to storage, plus a share of the frame materials (provisional share, not final).
- A satellite can be saved in the hangar with empty slots, but launch requires all eight slots filled.
- The station refuses to dismantle the last satellite in the hangar (confirmed 30 December 2026, D-131).
- The New Run starter stock values are confirmed (confirmed 30 December 2026, D-131; values listed in the change log).

The user selected the hangar approach for additional satellites, with fleet-style independent operations left as a possible future expansion or something that might make sense at larger scale or on another planet.

**CONFIRMED DIRECTION / DETAILS OPEN**
The user was interested in fleet expansion later, but did not confirm independent satellites performing autonomous salvage operations as a launch requirement.

**UNRESOLVED**
- Final contents, amounts, and units of each fixed construction recipe, including the two starter-frame material variants (provisional realistic values are confirmed for now).
- Final values and units of the minimal role-based component statistics, quality names, and rarity categories (provisional placeholders are confirmed for now).
- Exact size of the scrap-mix frame effects, frame-material recovery share, and other provisional values.
- Whether repairs consume time or power in a later version (currently instant and free).
- Whether multiple satellites can be deployed in later campaign stages.

## 8.6 Base storage and cargo unloading

**CONFIRMED — 29 December 2026**

- On arrival at the base, cargo unloads automatically into base storage.
- Base storage is unlimited.
- The player can use stored goods to repair satellites and prepare for an expedition; a certain amount of stored goods is required to prepare.
- The player can access base storage while inside an owner-decided radius of the station. Outside that radius, only the satellite's limited onboard storage is available.
- **Sixth batch (supersedes D-119):** When the satellite enters the station radius, it docks automatically. The cargo transfer panel opens automatically as part of docking. There is one station radius, not a separate larger approach radius.

**DETAILS OPEN**
- The exact station radius value (a provisional realistic value is allowed) and how it is shown to the player.
- Which goods can be moved in the cargo transfer panel.
- The preparation kit is a base kit plus an extra charge per filled slot (fourth batch).
- The exact base kit goods and amounts, the per-slot extra charge, and the exact stored goods required for each repair action remain open; realistic provisional values are allowed.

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

**CONFIRMED — 30 December 2026 (owner answers, D-130)**

- Condition warnings occur at 80%, 50%, and 30% for the frame and for each installed part separately. Each part's warning is tracked separately, so a repair above a threshold allows a later warning again.
- The failure rule is: the satellite is lost when all eight slots and the fixed PDU are below 10% condition. Destroyed parts and empty slots count as below 10%. The frame does not count in this check; the frame has its own 0% loss rule.
- The outcome is loss of the satellite. It is not only a warning. The lost satellite becomes debris (section 9.2).
- The check runs continuously while flying, after any condition change. The station does not refuse launch for a satellite that meets the rule; the satellite is lost in flight when the check runs.

**CONFIRMED DIRECTION — 29 December 2026**

- Lost-satellite recovery can be partial or full.
- The longer a lost satellite is left, the farther its parts drift apart and the more they degrade.
- CPU and RAM degrade especially in freezing cold. They remain recoverable if the main enclosure is still intact.
- The player must fly out and collect a lost satellite like other space junk, using the normal salvage passes. Recovery is not automatic or guaranteed.
- A lost satellite and its debris can hit the base. Exact collision, damage, and base-failure consequences are open.

**UNRESOLVED**
Whether fuel exhaustion and the all-components-below-10% condition are the only ways to disable a satellite, or whether collision/other catastrophic events can also disable it. Exact recovery duration, drift and degradation rates, which parts are lost, base-collision damage, and whether cargo remains recoverable are also open.

Resolved 30 December 2026 (D-130): the 80/50/30 warnings track the frame and each installed part separately; "all installed components" means the eight slot parts and the fixed PDU, with destroyed parts and empty slots counted as below 10%; the check runs continuously while flying; launch is not refused, and the satellite is lost in flight when the check runs. With the provisional 75/25 collision split across nine installed parts, the frame reaches 0% long before installed parts reach the warning bands, so the all-components rule needs another damage source or a later balance change to occur through collisions alone.

## 9.2 Lost satellites become debris

**CONFIRMED**

A disabled or lost satellite is not automatically returned to the base. It becomes another piece of orbital debris. Its location is uncertain.

The player must launch another satellite and return to the area to search for it. Recovery requires repeated passes. Some materials or components may be lost depending on how far the player must travel and the circumstances of recovery.

The satellite is a salvage target, not a guaranteed rescue marker.

## 9.3 CPU-dependent recovery estimates

**CONFIRMED**

The owner refined the CPU-recovery information tiers on 29 December 2026:

- **Low capability:** shows only the last known position.
- **Medium capability:** provides a potential search grid.
- **High capability:** uses factors including the last thrust and last position to map likely locations.
- Drift applies to the estimates. Recovery uses normal salvage passes.

**CONFIRMED DIRECTION / DETAILS OPEN**

This is an important gameplay consequence of CPU quality. Better hardware helps the player find expensive lost equipment.

The exact accuracy model, search-grid size, CPU thresholds, drift calculation, confidence display, and recovery interface remain unresolved.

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

**CONFIRMED — 30 December 2026 (D-132):** When the player quits while an expedition is active (including closing the window), the game marks the active satellite as lost debris and saves that before exit. The next start resumes at the station without the active satellite. Quitting from the station menu still does not lose a satellite.

## 9.5 Docking, saving, and station menu

**CONFIRMED**

- Arrival at the base automatically docks the satellite.
- Docking ends flight and opens the station menu. The active flight session ends.
- Docking automatically saves the campaign.
- Save slots overwrite. One backup snapshot is kept: when a new save is written, the previous save becomes the snapshot.
- There is no playable station interior. There is no walking around the station or operating machinery in a station level. The station is represented through menus.
- The station menu is a normal menu.
- The top bar includes Settings plus Save, Quit, and New Run buttons. A menu button on the top bar can group save, quit, and runs.
- A hangar bar gives access to other satellites.
- A construction shop handles building and repair.
- The earlier confirmed station-menu options remain: Hangar, Achievements, Easter eggs, Quit, Save, and New run.
- Achievements and Easter eggs sit in the main station menu list: Hangar, Construction shop, Achievements, Easter eggs, Launch. The top bar keeps Settings and the Save/Quit/New Run button group (sixth batch).
- Launch is a simple pop-up window with a launch action. All core interactions must remain keyboard-accessible; "click launch" in the owner's description does not remove the keyboard-only requirement.
- New Expedition sends the satellite/player out again for another pass without erasing campaign progress.
- New Run is a factory reset. It erases storyline progress, recovered-component progress, all satellites, and all other campaign progress.
- The starting state after New Run is one basic satellite in the hangar, built ready to fly from the lowest-quality core parts and the starter frame.
- The first version has one automatic save plus one backup snapshot.

**DETAILS OPEN**
- The exact station radius that triggers automatic docking (a provisional realistic value is allowed).
- The save format and migration rules.
- Exact menu labels and ordering, and Settings contents.
- Which construction-shop actions are repair and which are new construction (the shop handles both, per D-088).

## 9.6 Persistent campaign

**CONFIRMED**

The user selected persistent progression with elements of a larger campaign narrative. There is one active run/expedition at a time.

- Returning to the station preserves campaign progress through automatic saving on arrival.
- Save slots overwrite; the previous save becomes one backup snapshot.
- The first version has one automatic save plus one backup snapshot.
- New Expedition relaunches the satellite/player on another pass without wiping campaign progress.
- New Expedition launch consumes a preparation kit of stored goods that depends on the launched satellite (a base kit plus an extra charge per filled slot), shown in the launch pop-up.
- New Run is a factory reset that erases storyline progress, recovered-component progress, all satellites, and all other campaign progress.

**UNRESOLVED**
The exact preparation kit contents and amounts, save format, and save migration rules remain unresolved.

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

**STATUS — 29 December 2026:** The owner supplied the component/system family list in section 8.1.1, but did not resolve base power storage, base consumers, degradation, time while away or closed, warning/failure thresholds, emergency recovery, or base repair/expansion. These remain unresolved and block only the base-upkeep parts of Milestone C.

**CONFIRMED — 29 December 2026 (Stage 1 fifth batch):** The base stays safe in the first playable slice. Base power, upkeep, and failure are not simulated yet. The confirmed base-maintenance direction remains planned and must not be invented.

**CONFIRMED — 29 December 2026 (Stage 1 sixth batch):** The owner asked for a very simple provisional base drain in the overnight work: a slow power drain that gives warnings but does not cause failure yet. This is a clearly labelled, replaceable placeholder, not a final base-power rule. Base power storage, consumers, degradation, thresholds, and failure remain open.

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

These prototype files were removed from the repository root on 30 December 2026 as part of repository cleanup; they remain available in Git history. The list above records the earlier review only.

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
| D-071 | Arrival at the base automatically docks the satellite and ends the flight session. Confirmed 29 December 2026. |
| D-072 | Docking automatically saves the campaign. Confirmed 29 December 2026. |
| D-073 | Save slots overwrite. One backup snapshot of the previous save is kept. Confirmed 29 December 2026; exact slot count and snapshot scope open. |
| D-074 | New Expedition relaunches the satellite/player on another pass without erasing campaign progress. New Run is a factory reset that erases storyline progress, recovered-component progress, all satellites, and all other campaign progress. Confirmed 29 December 2026. |
| D-075 | On arrival at the base, cargo unloads automatically into base storage. Confirmed 29 December 2026. |
| D-076 | Base storage is unlimited. Confirmed 29 December 2026. |
| D-077 | Base storage is accessible inside an owner-decided radius of the station. Outside that radius, only the satellite's limited onboard storage is available. Confirmed 29 December 2026; radius open. |
| D-078 | Stored goods are used for repairs and expedition preparation; a certain amount of stored goods is required to prepare. Confirmed 29 December 2026; exact quantities open. |
| D-079 | Owner-defined component/system families: computing and avionics (CPU, flight controller, RAM, storage; radar/scanner, communications array, navigation sensor as potential additions); power (solar panels, battery, PDU); propulsion and fuel (thrusters, fuel banks, reaction wheels); collection and salvage (scoops, active claws, manipulator arm); structure and protection (frame, metal sheeting, insulation, impact shielding); connections and infrastructure (cables, junction boxes, radiators). Confirmed direction 29 December 2026; exact models, statistics, slots, and first-version scope open. |
| D-080 | Hangar capacity is unlimited. Launch is a simple pop-up window with a launch action, still keyboard-accessible. Confirmed 29 December 2026. |
| D-081 | Condition loss is caused by impacts, with much slower degradation as time passes. Confirmed 29 December 2026. |
| D-082 | Construction uses fixed recipes that depend on inventory. Repairs can consume smaller amounts for smaller condition increases. Confirmed 29 December 2026; exact quantities, units, and recipe contents open. |
| D-083 | Lost-satellite recovery can be partial or full. Longer delay causes parts to drift farther apart and degrade more. Confirmed direction 29 December 2026. |
| D-084 | CPU and RAM degrade especially in freezing cold but remain recoverable if the main enclosure is still intact. Confirmed direction 29 December 2026. |
| D-085 | Debris is stationary or in a slower orbit; the satellite passes once and must come around again. Lost satellites are recovered like normal space junk with salvage passes. Confirmed 29 December 2026. |
| D-086 | Lost-satellite debris can hit the base. Confirmed direction 29 December 2026; collision and damage details open. |
| D-087 | CPU recovery estimates: low gives the last seen position; medium gives a potential search grid; high uses factors including last thrust and last position to map likely locations. Drift applies. Confirmed direction 29 December 2026; thresholds and accuracy values open. |
| D-088 | Station menu is a normal menu. The top bar has Settings and Save, Quit, and New Run buttons, and a menu button can group save/quit/runs. A hangar bar accesses other satellites; a construction shop handles building and repair; launch uses a simple pop-up window. Confirmed direction 29 December 2026. |
| D-089 | Owner feedback: prototype time progression feels too slow and faster time acceleration is desired. Confirmed direction 29 December 2026; final pacing values open. |
| D-090 | Construction combines a fixed frame/chassis recipe with player choice of compatible parts in typed slots. Several crafting recipes exist, including alternative material variants for the same frame (for example, a chassis can use scrap metal and ordinary metal instead of ordinary metal alone). The chosen material variant affects how easily the frame loses condition. The owner's "several yk" note meant several crafting recipes, not a unit. Confirmed 29 December 2026. |
| D-091 | Component mounting uses typed slots; each slot accepts only the compatible type, and frame recipes define their slots. Confirmed 29 December 2026; slot counts and compatibility details open. |
| D-092 | Cables and insulation have a dual role as installed systems and as consumable resources. Metal sheeting is a consumable resource only and is not an installed component. Confirmed 29 December 2026. |
| D-093 | The flight controller is a separate installed component and an optional upgrade, not part of the CPU. Confirmed 29 December 2026. |
| D-094 | The first-version functional component scope is core flight plus power dependency. Deferred family members remain planned. Hard mode remains planned as selectable from the start once implemented. Confirmed 29 December 2026; exact member list open. |
| D-095 | The starting state after New Run is one basic satellite in the hangar. Confirmed 29 December 2026; the basic satellite's components are open. |
| D-096 | Each frame recipe defines its own typed slots, including the number and layout of slots. Confirmed 29 December 2026; exact per-frame slot counts remain open. |
| D-097 | The construction shop presents one frame recipe with a material sub-choice, not a separate recipe for each material variant. Confirmed 29 December 2026. |
| D-098 | Cables and insulation exist as installed instances with their own condition, plus loose consumable stock. Confirmed 29 December 2026. |
| D-099 | First-version components use minimal role-based statistics: mass, condition, quality, one main role statistic, and power draw where relevant. Confirmed 29 December 2026; exact values, units, quality levels, and rarity categories remain open. |
| D-100 | Repairs are performed at the station. A limited emergency in-flight repair is also available. Confirmed 29 December 2026; the limits and costs remain open. |
| D-101 | Launching an expedition consumes a fixed preparation kit of stored goods, shown in the launch pop-up. Confirmed 29 December 2026; the kit contents and amounts remain open. Refined by D-106: the kit depends on the launched satellite. |
| D-102 | First-version component set (core flight and power): structural frame, CPU, thruster, fuel bank, solar panel, battery, power distribution unit (PDU), installed cables, installed insulation, and collection scoop. Deferred: flight controller (optional upgrade), RAM, storage, reaction wheels, junction boxes, radiators, impact shielding, active collection claw, and manipulator arm. Confirmed 29 December 2026. |
| D-103 | New Run starts with a ready-to-fly basic satellite: the starter frame with every slot filled by the lowest-quality part of the core set, including fitted cables and insulation. Confirmed 29 December 2026. |
| D-104 | The first version has one starter frame recipe with eight typed slots: 1 propulsion, 1 fuel, 1 computing, 2 power, 1 utility (collection scoop), 1 connection (cables), and 1 protection (insulation). Confirmed 29 December 2026; PDU mounting is open because this layout has no dedicated PDU slot. |
| D-105 | Emergency in-flight repair is limited to one repair per component per flight, gives a small condition increase, and uses only loose stock carried on board. The frame cannot be repaired in flight. Confirmed 29 December 2026; exact amounts open. |
| D-106 | The preparation kit consumed on launch depends on the launched satellite: a heavier or larger satellite needs a larger kit. Confirmed 29 December 2026; exact scaling rule and amounts open. |
| D-107 | Each repair material has a clear repair use: metal sheeting for frame/structure damage, scrap or ordinary metal for general components, loose cables for installed cables, and loose insulation for installed insulation. Smaller amounts give smaller condition increases. Confirmed 29 December 2026; exact amounts open. |
| D-108 | The PDU is a fixed fitting of the starter frame, not a swappable part. The starter frame keeps eight slots, and the ready-to-fly satellite includes the PDU. Confirmed 29 December 2026. |
| D-109 | The preparation kit is a base kit plus an extra charge for each filled slot. The launch pop-up shows the base goods and the extra goods per filled slot. Confirmed 29 December 2026; exact goods and amounts open. |
| D-110 | For each repair, the player chooses a small or a large repair. Each uses the right material in proportion to the condition it restores. Confirmed 29 December 2026; exact amounts open. |
| D-111 | Component statistics use provisional, realistic placeholder values chosen during implementation. The owner confirmed that these values are not final and can be replaced. |
| D-112 | Quality has three provisional levels (low, standard, high) and rarity has three provisional levels (common, uncommon, rare) for the first version. Names and thresholds can change later. Confirmed 29 December 2026. |
| D-113 | The starter frame has two material variants: standard metal and scrap mix. The scrap mix is cheaper and loses condition faster. Confirmed 29 December 2026; exact costs and durability effect open. |
| D-114 | Construction recipe contents and amounts use provisional, realistic values for the first playable slice, clearly labelled as not final. Confirmed by the owner 29 December 2026. |
| D-115 | The scrap-mix frame variant has both effects: a lower maximum condition and higher condition loss per impact than the standard metal variant. Confirmed 29 December 2026; exact size of the effects open. |
| D-116 | Emergency in-flight repair applies to any installed part except the frame, including installed cables and insulation, using loose stock of the same material. Confirmed 29 December 2026. |
| D-117 | The base stays safe in the first playable slice. Base power, upkeep, and failure are not simulated yet and remain planned. Confirmed 29 December 2026; base rules still open. |
| D-118 | The first version has one automatic save plus one backup snapshot. Confirmed 29 December 2026; save format and migration rules open. |
| D-119 | Base storage access uses a larger approach radius than the docking radius: inside the approach radius base storage is accessible, and at the docking radius automatic docking occurs. Confirmed 29 December 2026; exact radii open. Superseded by D-122. |
| D-120 | Dismantling is allowed at the station with full part recovery: every installed part returns to storage, plus a share of the frame materials (provisional share). Confirmed 29 December 2026. |
| D-121 | Station repairs are instant menu actions on an installed component, with no time or power cost for now. The player chooses small or large. Confirmed 29 December 2026. |
| D-122 | When the satellite enters the station radius, it docks automatically, and the cargo transfer panel opens automatically. There is one station radius; the larger approach radius from D-119 is superseded. Confirmed 29 December 2026. |
| D-123 | Achievements and Easter eggs sit in the main station menu list: Hangar, Construction shop, Achievements, Easter eggs, Launch. The top bar keeps Settings and the Save/Quit/New Run button group. Confirmed 29 December 2026. |
| D-124 | A satellite can be saved in the hangar with empty slots, but launch requires all eight slots filled. Confirmed 29 December 2026. |
| D-125 | The owner authorised realistic provisional values for all remaining open balance numbers: scrap-mix effects, repair amounts, preparation kit base goods and per-slot charge, docking radius, storage radius, cargo limits, and collision damage. The later nine-object, 65 kg prototype debris field, crossing orbits, fixed yields, and recovered component quality/condition/mass are also D-125 engineering test placeholders, not final salvage rules or balance. All provisional values are labelled not final and easy to replace. Confirmed 29 December 2026. |
| D-126 | Debris collisions cause condition loss based on relative speed and a provisional damage value. Confirmed 29 December 2026. |
| D-127 | A component that reaches 0% condition is destroyed and must be replaced with another part. Confirmed 29 December 2026. |
| D-128 | A very simple provisional base drain (a slow power drain that gives warnings but no failure yet) is added to the overnight work as a labelled, replaceable placeholder. Confirmed 29 December 2026; base power rules remain open. |
| D-129 | One collision splits its damage: the frame takes 75% (the scrap-mix frame's higher impact multiplier applies to the frame share only) and installed parts take 25% in total, split equally across every installed slot part and the fixed PDU; empty slots take no share. The 75/25 shares are provisional values, not final. Confirmed 30 December 2026. |
| D-130 | Section 9.1 failure rule: condition warnings occur at 80%, 50%, and 30% for the frame and each installed part separately; the satellite is lost when all eight slots and the fixed PDU are below 10% condition (destroyed parts and empty slots count as below 10%; the frame is excluded and keeps its own 0% loss rule). The check runs continuously while flying after any condition change. Launch is not refused; the satellite is lost in flight when the check runs. Confirmed 30 December 2026. |
| D-131 | Provisional rules confirmed: the New Run starter stock values; the last-satellite dismantle guard; the fixed PDU requirement for launch; and station-only repair of a surviving fixed PDU (no emergency in-flight PDU repair), with a destroyed PDU replaced by a built spare. Confirmed 30 December 2026. |
| D-132 | Quitting during an active flight (including closing the window) marks the active satellite as lost debris and saves that before exit; the next start resumes at the station without it. Quitting from the station menu does not lose a satellite. Confirmed 30 December 2026. |

---

# 15. Proposals that must not be mistaken for confirmed requirements

The following ideas appeared in assistant messages or were discussed tentatively. They may be revisited, but they are not locked. The current Qt/C++ implementation architecture is no longer a proposal; it is recorded in the confirmed decisions register.

1. **A particular project directory structure or domain-model class list.** The repository has an initial layout, but the final domain model remains open.
2. **A specific Omarchy theme file path or palette-reading implementation.** Verify current Omarchy documentation before using.
3. **A specific Shift + arrow or Alt + arrow combination for generated route selection.** The modifier was not conclusively selected.
4. **A precise CPU tier system or numerical accuracy scale.** Low/medium/high information types are confirmed direction (D-087); exact thresholds and values are not set.
5. **A fixed maximum number of manual waypoints based on CPU.** The rule is not set.
6. **A specific spline/curve algorithm for manually plotted paths.** Implementation is open.
7. **A fixed list of base subsystems beyond the confirmed power/solar requirement.** Batteries, cooling, communications, life support, and similar systems are not confirmed; the owner's 29 December component list did not settle base upkeep.
8. **Automatic saving immediately upon docking.** Superseded by D-072: auto-save on arrival is confirmed; exact slot count and backup scope remain open.
9. **Independent autonomous fleet operations.** A possible later expansion, not a confirmed first-release feature.
10. **A specific construction recipe or mandatory one-of-each component rule.** Fixed recipes that depend on inventory are confirmed (D-082); exact recipe contents and required-part rules are open.
11. **Exact repair costs, quantities, or field-repair rules.** The owner confirmed that smaller amounts can give smaller condition increases (D-082); exact amounts and units are open.
12. **Exact visual palette, accent colours, scanline intensity, flicker rate, or pixel-art pipeline.** Not decided.
13. **Exact narrative explanation for humanity's disappearance.** Not decided.
14. **Exact identity, dialogue, or backstory of the teenager on Titan.** Not decided.
15. **A mandatory Mars progression stage.** Mars's role in the campaign is open.
16. **A specific post-Titan free-roam or post-game mode.** Post-ending structure is open.
17. **A particular campaign/base degradation rate, failure timer, or recovery grace period.** Not decided.
18. **A particular save-slot count, autosave system, or campaign reset policy.** Partly superseded: auto-save on arrival, overwriting slots with one backup snapshot, New Expedition, and New Run factory reset are confirmed (D-071 to D-074); exact slot count and backup scope remain open.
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
- Is there an emergency recovery period?
- Can the player upgrade or expand the base?
- What arrival radius or condition triggers automatic docking?
- How many save slots exist, and is the one backup snapshot per slot or for the whole campaign?
- Where do Achievements and Easter eggs live in the new station menu?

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
- What is the onboard storage capacity, and does it differ by satellite or frame?
- What defines the station storage-access radius?
- Are all recovered objects automatically collected?
- How does the player distinguish a component from raw material?
- How many passes does a large object require in the final game?
- Can large objects break apart or drift during ordinary salvage? Lost satellites do drift and degrade.
- How are salvage risks and rewards calculated?

## 17.5 Components and construction
- What exact contents, material variants, amounts, and units does each construction and repair recipe use?
- How many typed slots does each frame have, and which component types fit each slot?
- What are the durability effects of frame material variants such as scrap metal versus ordinary metal?
- What are the quality levels, rarity categories, and component statistics?
- Which exact members are in the first-version functional set (core flight plus power dependency), and which members are deferred?
- Which parts make up the New Run basic satellite?
- Which repairs can be done in flight?
- Can a satellite be dismantled?
- What is the relationship between fuel-bank size, fuel mass, and total satellite mass?

## 17.6 Failure and recovery
- The owner answered on 30 December 2026 (D-129 to D-132): collision damage splits 75% frame / 25% installed parts split equally across installed slot parts and the fixed PDU; condition warnings at 80%, 50%, and 30% for each part separately; loss when all eight slots and the PDU are below 10%; quit during flight marks the active satellite lost. Final balance shares, recovery rates, and base-collision damage remain open.
- Are fuel exhaustion and all components below 10% the only satellite-failure conditions?
- What other collision or system failures can disable a satellite?
- How long can a lost satellite remain recoverable, and at what rates do parts drift apart and degrade?
- What determines which components/materials are lost, and what criteria allow partial or full recovery?
- What exact protection does the "main enclosure" provide to CPU and RAM?
- Can a lost satellite collide with other debris or the base, and what damage does it cause?
- What happens to cargo aboard a satellite that is lost?
- What are the CPU low/medium/high thresholds and search-grid rules?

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

## 30 December 2026 — Owner answers on collision damage, failure warnings, provisional rules, and quit behaviour

- Recorded owner answers (D-129 to D-132): one collision splits its damage 75% to the frame (scrap-mix multiplier on the frame share only) and 25% to installed parts, split equally across the eight slot parts and the fixed PDU (D-129); condition warnings at 80%, 50%, and 30% for the frame and each part separately, with satellite loss when all eight slots and the PDU are below 10% (destroyed parts and empty slots count; the frame is excluded), checked continuously while flying, and launch is not refused (D-130); New Run starter stock, the last-satellite dismantle guard, and the PDU launch requirement are confirmed, and the fixed PDU is station-repair only with no emergency in-flight repair (D-131); quit during flight marks the active satellite as lost debris in the save (D-132).
- Implemented in the core, controller, and QML: `collisionDamageSplit` and `BaseCampaign::applyCollisionDamage`, `conditionWarningLevel`, `allInstalledComponentsBelowFailureCondition`, `SimulationController::updateConditionWarnings` and `evaluateFlightFailure`, station-only PDU repair (the PDU emergency repair API was removed), and `prepareForQuit`/`quitApplication` plus the QML window `onClosing` hook. Collision messages now name damaged parts and destroyed parts; part destruction and emergency repair on installed slot parts are reachable in play.
- PROVISIONAL implementation values (not final): collision shares 75% frame and 25% installed parts; warning thresholds 80/50/30%; failure threshold below 10% condition. These are easy to replace.
- Balance consequence to note (not a design change): with the provisional 75/25 split across nine installed parts, the frame reaches 0% long before installed parts reach the warning bands (about 3.7% installed-part loss when the frame is destroyed). The all-components-below-10% loss rule and installed-part warnings therefore need another damage source or a later balance change to occur through collisions alone.
- Tests: core tests cover the 75/25 split, equal part share, empty slots, scrap-mix scope, part destruction, frame cap, warning bands, and the failure rule; controller tests cover split collision wear, per-part warnings, the all-parts loss rule, launch with failing parts, PDU emergency-repair exclusion, and quit-during-flight save/loss. Earlier local checks on the Task 1 parent passed. Current combined validation and the unpushed/CI limitation are recorded in the combined integration entry above.
- Achievements and Easter eggs content, final balance values, and base power/upkeep/failure rules remain open for an owner brainstorm.

## 30 December 2026 — Repeatable prototype expedition test scenario

- D-125 provisional engineering content now extends the deterministic debris field to nine objects with 65 kg total yield. It can recover all eight first-version slot component families and includes enough Scrap Metal, Ordinary Metal, and Electronics across the scenario to cover the provisional preparation-kit and spare-PDU recipes. The original early Solar Panel Shard and Avionics Module onboarding crossings, large-wreck multi-pass behavior, and capture hysteresis remain in place.
- These yields, component qualities/conditions/masses, object identities, and crossing orbits are test placeholders only. They demonstrate that the station loop can be repeated and a replacement satellite can be assembled; they do not establish final salvage rules, encounter frequency, or balance.
- Core tests exercise all component families and material availability across separate 20 kg loads. Controller tests exercise launch, capture, dock/unload, station reinvestment, satellite loss, replacement assembly/launch, and save/load with deterministic test hooks.

## 30 December 2026 — Combined Task 1/2 local integration

- Integrated component-condition telemetry and the repeatable prototype expedition scenario on local branch `feature/repeatable-prototype-loop` (Task 1 `3edf48c`, Task 2 `3417a33`, merge `0c4bf20`). The condition list presents frame, installed components, and PDU using core-owned D-130 labels. The nine-object/65 kg D-125 salvage scenario makes each first-version slot family recoverable and supports deterministic full-loop controller tests.
- Combined local validation: Qt 6.8.3 native build passed; CTest 26/26; five-second offscreen startup exited 124 with no QML warnings; fresh Qt 6.8.3 WebAssembly build passed and all five runtime files were present; Python helper tests passed 5/5.
- These commits are unpushed because GitHub writes return 403 in this workspace; no GitHub Actions result exists for them. Visual UI inspection and real-device browser testing remain unverified.

## 30 December 2026 — Component condition telemetry

- Implemented the confirmed D-032 / section 8.4 / section 11.2 right-panel requirement: the panel lists the frame, each installed slot component, and the fixed PDU with condition percentages. It uses core-owned condition labels derived from the D-130 80%, 50%, and 30% warning bands and marks zero-condition components as destroyed. These labels present the existing provisional rules; they add no new balance thresholds.
- Added deterministic core classification tests, controller tests for stable ordering and live values including station repair, and a QML test for warning/destroyed presentation.

## 30 December 2026 — Lost-satellite recovery visibility and attribution

- The station menu now presents the identity, recorded frame variant, time since loss, last-known orbit, and count of recorded slot/PDU parts for each lost satellite. Launch and salvage feedback identify lost-satellite debris and recovered parts/materials.
- Salvage completion is attributed to the originating lost-satellite record, and only a record whose own generated debris objects have all completed recovery is removed. This uses the existing record contents and debris objects; it adds no recovery tier, rate, parts-lost rule, or balance value.
- Added core summary, controller visibility/recovery/save tests, and retained the existing D-125 degradation and drift placeholders without change.

## 29 December 2026 — Milestone C controller/QML wiring and provisional values

- Wired the Milestone C core into `SimulationController` and QML: automatic docking inside the station radius with automatic cargo unload, automatic save plus one backup snapshot, keyboard-driven station menu (hangar, construction shop, launch pop-up, Achievements placeholder, Easter eggs placeholder, save, New Run with confirmation, quit), station repairs (small or large), dismantling, preparation-kit consumption on launch, emergency in-flight repair key, speed-based collision damage, and the provisional base drain with warnings in the footer and menu.
- Added the destroyed fixed-PDU replacement path: build a spare PDU from a provisional recipe and install it on a satellite whose PDU is gone. Added lost-satellite recovery: a lost satellite becomes salvage objects on its last orbit; delay degrades parts (CPU faster) and drifts them apart; recovery uses normal salvage passes.
- PROVISIONAL implementation values (D-125, not final balance, replaceable): station circular orbit radius 7400 km at initial angle 0.4655 rad; docking radius 450 km; collision radius 120 km (prototype passes graze at 86-250 km for the large wrecks, so close passes register as hits); collision reference speed 2 km/s, giving 25% frame loss at 2 km/s so those close passes cause about 10% frame wear per flight; New Run starter stock Scrap Metal 40 kg, Ordinary Metal 60 kg, Metal Sheeting 20 kg, Electronics 10 kg, Cables 6 kg, Insulation 6 kg; spare PDU recipe 4 kg Ordinary Metal + 1 kg Electronics; preparation kit 1 kg Scrap Metal base plus 0.5 kg Scrap Metal per filled slot and 1 kg Electronics (tuned so one coasting-flight salvage haul covers the next kit); lost-satellite degradation 3% per hour (CPU +3% per hour extra, floor 5%), drift 0.05 rad per hour, initial separation 0.02 rad; one small salvage object per slot part or PDU (1 kg Scrap Metal plus the degraded component) and one frame-debris object with half the frame recipe; save file `campaign.save` with one backup `campaign.backup` in the application data directory.
- Implemented confirmed menu and docking rules (30 December 2026, branch `feature/milestone-c-menu-fixes`): the top bar has a SETTINGS placeholder button and the main station menu lists Hangar, Construction shop, Achievements, Easter eggs, Launch first, followed by Base Storage / Cargo Transfer, Save, New Run, and Quit (D-088, D-123). Docking opens the Base Storage / Cargo Transfer panel automatically (D-122). Settings is refused with a message during an active flight. Controller tests cover the menu order, the Settings placeholder and the automatic docking screen.
- Completed the construction loop in the station menu: the construction shop lists compatible stored parts for each empty slot, removes installed parts back to storage, and the root menu has a base storage / cargo transfer panel showing all stored materials and loose parts. A Settings placeholder item exists in the main menu.
- The replacement-PDU install item appears only when the active satellite has no PDU (a constructed frame arrives with its fixed PDU fitted). The in-flight footer shows frame condition with one decimal.
- Historical prototype reachability limit (resolved by the D-125 test-scenario extension above): the original four-object field yielded only CPU, solar-panel, and battery parts. The expanded field now supplies all eight slot families. Collisions still damage installed parts through the D-129 split; under the provisional 75/25 shares the frame reaches 0% first. Lost-satellite debris objects are generated and recoverable once another launch-ready satellite flies. The provisional save format stores campaign time and lost-satellite debris records, so debris keeps drifting and degrading after a load.
- Achievements, Easter eggs, and Settings screens are placeholders only; their content remains open.
- Local verification (not committed): the controller and core were built and run with g++ against temporary Qt stub headers. A live flight run confirmed first salvage (3.5 kg at about 350 simulated seconds), collision damage from close passes of the large wrecks (frame fell to 89.4%), automatic docking at about 5068 simulated seconds, cargo unload, save, base drain, and the storage panel; a station large repair then restored the frame to 100%. A multi-flight run (ten coasting flights without repairs) wore the frame from 100% to 0% and triggered the lost-satellite transition on flight 10 (SIGNAL LOST, empty hangar, launch screen shows NO SATELLITE, save and backup written). On 29 December 2026 the branch was also built and tested locally with a real Qt 6.8.3 toolchain: the native build succeeded, CTest passed 26 of 26 tests (including the Qt Test controller suite and the Qt Quick Test keyboard-handler suite with 11 passed), and the app stayed up for the 5-second offscreen startup check with no QML errors. The build defines QT_NO_KEYWORDS because the Qt-free core uses `slots` as a struct member name. The provisional save format now stores campaign time and lost-satellite debris records. The WebAssembly build with Qt 6.8.3 wasm_singlethread and Emscripten 3.1.56 also succeeded locally and produced all five runtime files; headless-Chrome browser checks were not run locally. A menu harness covered save/backup/load, spare-PDU build, dismantle, fit and remove parts, launch, New Run confirmation, and emergency repair. Real Qt/WebAssembly CI validation on the pushed head is still required.

## 29 December 2026 — Stage 1 sixth (final) answers

- Recorded owner answers to the final Stage 1 batch (D-120 to D-128): station dismantling with full part recovery plus a frame-material share; instant station repairs on installed components; one station radius with automatic docking and automatic cargo transfer panel (supersedes D-119); Achievements and Easter eggs in the main station menu list; launch requires all eight slots filled; realistic provisional values allowed for all remaining open numbers; debris collisions cause speed-based condition loss; a component at 0% condition is destroyed and must be replaced; a very simple provisional base drain with warnings and no failure.
- Updated sections 8.1.1, 8.2, 8.4, 8.5, 8.6, 9.5, 10.2, and the decision register.

## 29 December 2026 — Stage 1 fifth answers

- Recorded owner answers to the fifth batch (D-114 to D-119): provisional realistic construction recipe amounts; scrap-mix frame has both lower maximum condition and higher condition loss per impact; emergency in-flight repair applies to any installed part except the frame; the base stays safe in the first playable slice; one automatic save plus one backup snapshot; larger storage approach radius than the docking radius.
- Updated sections 8.1.1, 8.4, 8.5, 8.6, 9.5, 9.6, 10.2, and the decision register.

## 29 December 2026 — Stage 1 fourth answers

- Recorded owner answers to the fourth Stage 1 batch (D-108 to D-113): PDU as a fixed fitting of the starter frame with eight slots kept; preparation kit as a base kit plus a charge per filled slot; small or large repair chosen by the player; provisional realistic placeholder statistics that are not final; three provisional quality and three provisional rarity levels; two starter-frame material variants (standard metal and scrap mix).
- Updated sections 8.1.1, 8.2, 8.4, 8.5, 8.6, 9.6, and the decision register.

## 29 December 2026 — Stage 1 third answers

- Recorded owner answers to the third Stage 1 batch (D-102 to D-107): core flight and power first-version component set; ready-to-fly basic satellite with lowest-quality parts; one starter frame with eight typed slots; emergency in-flight repair limited to one repair per component per flight with a small gain and onboard stock only; satellite-dependent preparation kit; clear repair use per material.
- Noted that the chosen eight-slot layout has no dedicated PDU slot; recorded PDU mounting as open.
- Updated sections 8.1.1, 8.4, 8.5, 8.6, 9.6, and the decision register.

## 29 December 2026 — Stage 1 second answers

- Recorded owner answers to the second Stage 1 batch (D-096 to D-101): each frame recipe defines its own typed slots; one frame recipe with a material sub-choice; installed instances plus loose consumable stock for cables and insulation; minimal role-based component statistics; station repairs plus limited emergency in-flight repair; a fixed preparation kit consumed on launch.
- Updated sections 8.1.1, 8.4, 8.5, 8.6, 9.6, and the decision register.

## 29 December 2026 — Stage 1 first answers

- Recorded owner answers to the first Stage 1 batch (D-090 to D-095): framed recipe with chosen parts and material variants whose material affects durability; typed slots; dual role for cables and insulation with metal sheeting consumable-only; flight controller as a separate optional upgrade; first-version scope of core flight plus power dependency; one basic satellite in the hangar after New Run.
- Clarified that "several yk" meant several crafting recipes, not a unit.
- Updated sections 8.1.1, 8.4, 8.5, 9.5, 17.5, and the decision register.

## 29 December 2026 — Milestone C decisions, component families, and Stage 1 interview

- Recorded owner answers on docking/saving, cargo unloading/storage, component/system families, hangar/construction/condition, lost-satellite recovery, and station menu (D-071 to D-089).
- Corrected debris motion: debris is stationary or slower and does not travel with the satellite; a pass requires orbiting around again (section 7.5).
- Recorded owner feedback that prototype time progression feels too slow.
- Noted unresolved dual classification of cables, insulation, and metal sheeting; base upkeep remains open.
- Started the Stage 1 components-and-construction design interview. The uploaded master design document was not available at the stated path, and Herdr was unavailable in the workspace.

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
