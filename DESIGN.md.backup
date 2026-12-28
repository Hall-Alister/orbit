# ORBIT JANITOR

## Master Game Design & Project Continuity Document

**Document purpose:** This is the canonical continuity reference for the
Orbit Janitor game project. Upload it to the Orbit Game ChatGPT Project
and keep it updated as decisions change. It is intended to preserve the
concept, design decisions, architecture direction, and unresolved
questions across context windows.

**Status:** Concept and design phase. The game is not yet ready for
implementation. Do not begin coding or modify the repository until the
design has been sufficiently settled and the user explicitly moves into
the build phase.

**Project/repository:** `Hall-Alister/orbit`\
**Current working title:** Orbit Janitor\
**Primary target:** Standalone Linux desktop game, Arch Linux/AUR first\
**Compatibility goal:** Omarchy-friendly, with optional Quickshell
integration later

------------------------------------------------------------------------

# 1. Project vision

Orbit Janitor is a retro-styled, 2D top-down orbital salvage and
maintenance game. The player controls an autonomous orbital maintenance
satellite whose job is to collect space debris, recover useful
components, repair and improve itself, and keep an abandoned orbital
infrastructure system functioning.

The setting is a future in which humanity appears to have disappeared
from Earth and the surrounding orbital environment. The player initially
has no clear explanation for the silence. The maintenance satellite
continues its assigned work because that is what it was built to do.

The player is not a conventional spaceship pilot or combat hero. They
are an autonomous maintenance machine doing a thankless job in an
enormous field of abandoned infrastructure and rubbish.

The game should combine: - Accessible, arcade-first flight with
recognisable orbital physics and inertia. - Exploration and salvage. -
Component management, repair, construction, and meaningful resource
trade-offs. - A persistent orbital base that must be maintained. - A
dry, irritated flight-computer personality. - Gradual environmental
storytelling and a longer narrative mystery. - Achievements,
discoveries, logs, and nerdy environmental jokes.

The emotional atmosphere should evoke the loneliness and quiet
persistence of a small maintenance machine in a vast abandoned world,
without copying WALL-E's characters, story, dialogue, or specific
creative expression.

## Core player fantasy

"I am a tiny autonomous maintenance satellite trying to keep an
abandoned orbital system alive. I can improve my machine, discover what
happened, and eventually find out whether anyone is still out there."

The game should be funny, lonely, occasionally bleak, and quietly
hopeful without becoming sentimental or corny.

------------------------------------------------------------------------

# 2. Setting and narrative

## 2.1 The world

-   Earth is the central reference point for the main orbital playfield.
-   The orbital environment contains debris, derelict satellites,
    abandoned equipment, old transmissions, and commercial
    infrastructure.
-   Humanity appears to have vanished or gone silent.
-   The player begins with a maintenance assignment and gradually
    uncovers evidence about the wider situation.
-   A human colony survives on Titan.
-   The eventual long-term objective is to reach Titan and make contact
    with the colony.
-   Mars may be an optional intermediate destination or a separate
    expedition. It is not the location of the surviving human colony.

The story should be revealed through exploration, recovered data, old
transmissions, mission records, and the flight computer's changing
interpretation of events. Avoid dumping the entire backstory into an
opening cutscene.

## 2.2 Narrative progression

A broad intended arc:

1.  **Routine maintenance:** The player is doing ordinary orbital
    cleanup. Mission control does not respond. The silence is initially
    treated as an inconvenience.
2.  **Evidence of abandonment:** The player discovers increasingly old,
    strange, or incomplete records. The orbital environment suggests
    that the maintenance network has been left unattended.
3.  **A wider mystery:** Recovered transmissions and data fragments
    suggest that Earth is no longer functioning as expected. The flight
    computer's assumptions begin to change.
4.  **A signal:** The player detects a transmission associated with a
    human settlement. It is fragmented and initially difficult to
    interpret.
5.  **Titan:** The signal is traced to a human colony on Titan. The
    player begins preparing for a difficult long-distance journey.
6.  **Contact:** The endgame objective is to reach Titan and establish
    contact with the colony. A teenager on the colony is involved in the
    transmission/contact thread.

The Titan contact is a destination and narrative payoff, not necessarily
the end of every possible activity. The exact ending and post-game
structure are undecided.

## 2.3 Mars and other destinations

-   Mars is an optional destination or intermediate expedition.
-   A Mars journey should require planning and fuel stockpiling.
-   The player may discover old equipment, abandoned infrastructure, and
    additional story material there.
-   Do not accidentally move the human colony from Titan to Mars.

## 2.4 Humour and Easter eggs

The world should contain nerdy, environmental jokes rather than constant
jokes in every line.

Examples of intended subjects: - Starlink satellites appearing in absurd
quantities. - Commercial satellite infrastructure behaving like an
overgrown megastore or "buy now" ecosystem. - Old satellite
transmissions and obsolete advertisements. - The absurdity of humans
launching enormous quantities of objects into orbit and then leaving the
cleanup to a machine. - Fuel hoarding and the computer's irritation at
the player's plans for a Mars expedition. - Achievements and discoveries
for unusual salvage finds.

Starlink is a trademark. References can be satirical and recognisable,
but the game should not imply official affiliation or use protected
branding in a way that suggests endorsement. A fictional orbital
megastore/telecommunications network can carry the joke.

------------------------------------------------------------------------

# 3. The flight computer

The flight computer is a central character and the player's main source
of commentary and technical information.

## 3.1 Personality

-   Irritated, dry, sarcastic, and occasionally hostile.
-   Resents being trapped inside a "stupid piece of metal".
-   Does not behave like a friendly virtual assistant.
-   Has a sharp, intelligent, sometimes petty voice.
-   Humour should feel natural and character-based, not like a stream of
    generic one-liners.
-   Avoid corny sarcasm, forced catchphrases, motivational speeches, and
    sudden sentimental declarations.

The computer gradually becomes more curious and invested in the player's
continued operation and the wider mystery. This development should be
subtle. It should not abruptly turn into a cheerful companion.

## 3.2 Delivery

-   Contextual in-game toast notifications, inspired by the compact
    notification style of tools such as Herdr.
-   Mission logs and recovered transmissions.
-   Navigation and salvage recommendations.
-   Damage and maintenance warnings.
-   Occasional comments about the player's decisions.

Notifications should be useful first and entertaining second. The
interface must not become unreadable because the computer wants to make
another joke.

## 3.3 Example tone (illustrative only)

These are tone references, not final dialogue: - "Another day. Another
14,000 pieces of rubbish. I wonder whether the humans ever considered
simply not putting everything in space." - "Solar panel degradation
detected. I would suggest replacing it, but apparently we spent the
entire budget on one (1) collection scoop." - "Starlink satellites
detected. Again. I am beginning to suspect they reproduce." - "I have
attempted to contact mission control 4,832 times. I have received 0
responses. I am beginning to detect a pattern."

------------------------------------------------------------------------

# 4. Game structure and campaign persistence

## 4.1 One active expedition

-   There is one active expedition at a time.
-   The player may own multiple satellites in a hangar, but only one is
    used for the active expedition.
-   Additional fleet operations, where other satellites salvage
    independently, are a possible later expansion. They are not a
    first-release requirement.
-   A new satellite can be built and added to the hangar using recovered
    parts and materials.

## 4.2 The orbital base

The orbital base is a persistent, abandoned maintenance station and the
player's safe hub. It is more than a simple menu location: it is an
essential piece of infrastructure that must remain operational.

The base is effectively a small orbital datacentre / maintenance hub. It
requires power and other upkeep. Solar panels are needed to generate
power for it. Its systems and continued operation are central to
campaign survival.

Potential base systems include: - Solar generation and power
distribution. - Battery/storage capacity. - Computing and data
storage. - Communications. - Docking and hangar systems. -
Fabrication/repair systems. - Life-support is not assumed to be required
unless the station's design later calls for it.

The base could contain a commercial communications/data infrastructure
presence, including Starlink-like equipment or fictional megacorporate
infrastructure. This can support the satirical "buy-now megastore in
space" idea. The station should feel like abandoned infrastructure, not
a cosy human home.

## 4.3 Campaign failure

Campaign failure is distinct from losing a satellite on an expedition.

**Campaign failure occurs if the orbital base can no longer be
maintained**, particularly if its power and essential systems fail. The
base needs functioning power generation, including solar panels, and
enough operational capacity to keep the campaign infrastructure alive.

This is the overarching survival condition. The player is not simply
trying to keep one satellite alive; they are maintaining the orbital
base that makes continued expeditions possible.

Exact base subsystems, thresholds, degradation rates, and failure grace
periods remain to be designed.

## 4.4 Docking, saving, and quitting

-   Docking at the orbital base ends the active flight session and
    transitions directly to the station menu.
-   There is no walkable station interior and no station gameplay. The
    station is represented through menus and management screens.
-   The station menu includes a Save option.
-   The player must return to the base to save expedition progress.
-   The intended structure is similar to a "return to base to bank
    progress" survival loop.

**Confirmed decision: If the player quits the application during an
expedition without docking, the active satellite and its expedition are
lost.** The player does not get to resume that satellite exactly where
it was. The last valid station save remains the campaign's recovery
point.

The rationale is that the player chose not to dock and secure the
satellite. Quitting is not a free pause/save mechanism.

The exact treatment of any unsaved discoveries, recovered cargo, and
campaign time should be specified during detailed design. The baseline
rule is: no docking means no expedition save, and the satellite is lost.

## 4.5 Station menu

The station is a menu-driven management hub. Expected sections: -
Hangar: select an owned satellite. - Repairs and maintenance. -
Fabrication/construction. - Inventory and recovered resources. - Fuel
and expedition preparation. - Achievements. - Discoveries and Easter
eggs. - Mission records/logs. - Save. - New run / New expedition. -
Quit.

The exact menu hierarchy and whether docking auto-saves in addition to
the explicit Save option remain unresolved.

------------------------------------------------------------------------

# 5. Satellite failure and recovery

Losing an expedition satellite is serious, but it is not automatically
campaign failure.

## 5.1 Satellite loss

A satellite can become disabled or be lost during an expedition. It then
becomes debris somewhere in orbit rather than being magically returned
to the base.

The player may need to: - Launch another satellite. - Estimate the lost
satellite's location. - Search the relevant orbital area. - Make
multiple passes. - Recover surviving components and materials. - Accept
that some items may be unrecoverable or degraded.

A failed satellite is therefore both a loss and a future salvage target.

## 5.2 Recovery search and CPU quality

The flight computer can estimate where a disabled satellite may have
drifted using orbital/physics calculations and its last known state.

-   A better CPU produces more useful and accurate recovery estimates.
-   A damaged or low-quality CPU may provide a broad search area or poor
    confidence.
-   A very basic computer may only report the last known location.
-   Recovery should involve uncertainty rather than a guaranteed marker
    directly on the lost satellite.

The exact physics model and how uncertainty is represented are
undecided.

## 5.3 Multiple-pass salvage

Large debris and disabled satellites should require multiple passes to
recover. The player progressively removes usable components/materials
while the object remains a hazard.

Some materials or components may be lost, damaged, or become harder to
recover depending on time, orbital drift, and the distance travelled.
Exact degradation rules are not yet set.

------------------------------------------------------------------------

# 6. Flight and orbital navigation

## 6.1 View and movement

-   The main game view is a 2D top-down orbital map.
-   Earth is central to the main playfield.
-   The player's satellite moves around Earth on an orbital trajectory.
-   This is not a scrolling side-view space shooter.
-   Flight should feel continuous and inertial, not like moving a
    character freely in four directions.

## 6.2 Flight controls

Current intended control scheme: - **A/D** or **H/L**: lateral steering
relative to the current trajectory. - Arrow-key support may be
selectable in settings/configuration. - **W/S are not active flight
controls.** - Flight proceeds continuously along the current orbital
trajectory. - Lateral steering is for positioning and avoiding debris,
not for freely changing orbital altitude. - Altitude/orbit changes are
made through trajectory selection or plotting.

The exact key bindings should be configurable later.

## 6.3 Computer-generated routes

-   **Shift + left/right arrows** browse computer-recommended orbital
    paths.
-   The selected path is drawn thick and bright/colourful.
-   Other paths are thin and dotted.
-   The path preview should communicate expected salvage, risk, fuel
    expenditure, and confidence.
-   **Enter** commits to the selected path.
-   **Escape** cancels path selection.
-   The flight computer recommends routes but never commits
    automatically.

Route recommendations can estimate: - Salvage density. - Expected useful
components/materials. - Fuel cost. - Collision or damage risk. -
Confidence/uncertainty.

CPU quality and condition affect the accuracy of the recommendations. A
poor or damaged CPU can be confidently wrong or have wide uncertainty.
Do not make the UI imply perfect prediction.

## 6.4 Custom trajectory plotting

-   **P** enters custom plotting mode.
-   In plotting mode, **W/A/D** move the plotting cursor.
-   **Enter** places a waypoint.
-   The player repeats this to place a sequence of points.
-   The path is rendered as a curve/spline rather than a sequence of
    harsh straight corners.
-   **Enter twice** finalises and commits the plotted trajectory.
-   Fuel cost is calculated as each waypoint is placed.
-   The player has finite fuel and must retain enough reserve for
    evasive manoeuvres.
-   A poor route can leave the player without enough fuel to avoid a
    hazard or recover.

CPU quality may limit the complexity or number of waypoints that can be
planned, but this is not yet a final rule. The user likes the idea of
meaningful limitations.

## 6.5 Physics model

The intended approach is **arcade-first orbital physics with real
physical ideas underneath**: - Newtonian physics and inertia should be
recognisable. - Thrust and fuel use should matter. - Mass should
influence acceleration. - Orbital trajectories should be understandable
and strategically meaningful. - It should not become a full orbital
mechanics simulator. - The player should be able to learn it through
play.

The guiding description is "more arcade with physics writing on it and
some inertia physics."

------------------------------------------------------------------------

# 7. Salvage and collection

## 7.1 Standard collection

-   The default collection system is mostly passive.
-   Debris that enters the scoop's capture envelope is collected
    automatically.
-   Scoop components determine collection performance.
-   Collection should feel like intercepting and recovering material,
    not shooting debris.

## 7.2 Hard mode

A selectable hard mode is available from the beginning; it is not an
unlockable difficulty.

In hard mode: - The player uses active crab-claw-style scoops. - The
player must time scoop activation as debris passes. - Timing and
trajectory alignment become more important.

## 7.3 Large objects

-   Large debris, derelict satellites, and similar objects require
    multiple passes.
-   Each pass can recover a portion of the usable material or
    components.
-   The object remains a hazard until sufficiently cleared.
-   A large object should not disappear after one trivial contact.

------------------------------------------------------------------------

# 8. Components, resources, and progression

Rarity, quality, and condition are separate properties and must not be
conflated.

-   **Rarity:** How difficult the component is to find.
-   **Quality:** Its inherent performance/design level.
-   **Condition:** Its current physical state.

A rare component can be badly damaged. Repair restores condition, but
does not change the component's inherent quality.

## 8.1 Component families

Expected component types:

  -----------------------------------------------------------------------
  Component                           Main function
  ----------------------------------- -----------------------------------
  CPU / flight computer               Scanning, route prediction,
                                      recovery estimates, planning
                                      capability

  Battery                             Stores electrical energy

  Solar panels                        Generate electrical power

  Insulation                          Reduces damage to components

  Thruster                            Provides thrust/force

  Fuel bank                           Stores physical fuel capacity

  Collection scoop                    Determines salvage capture
                                      performance
  -----------------------------------------------------------------------

Additional component types may be introduced if they support a clear
gameplay role.

## 8.2 Component properties

Components can have: - Rarity. - Quality. - Condition/health. - Mass. -
Potentially compatibility or size constraints, to be designed.

Mass matters because it influences acceleration and flight performance.

## 8.3 Resources

Known resource categories include: - Metal and other repair/fabrication
materials. - Fuel. - Electrical energy. - Recovered components. -
CPU/computing hardware. - Batteries and solar panels as physical
components.

The exact resource taxonomy and crafting recipes remain open.

## 8.4 Repair, replacement, and construction

-   Recovered materials can repair damaged components.
-   Recovered components can replace or upgrade existing parts.
-   Components can be used to build new satellites.
-   New satellites join the hangar.
-   The player can choose among owned satellites for a new expedition.
-   A fixed recipe of one of each component exists in the old prototype,
    but a more flexible construction system is preferred for the future
    design. The final assembly rules are not yet decided.

## 8.5 Mass, power, and performance

The component system should create real trade-offs: - More fuel capacity
means more fuel can be carried, but adds mass. - A stronger thruster can
improve manoeuvrability but may consume fuel faster. - Better solar
panels increase power generation. - Larger batteries store more energy
but add mass. - Better insulation reduces component damage. - Better
CPUs improve scans and predictions. - Better scoops improve collection.

Avoid a system where every upgrade is a simple, unconditional
improvement. Equipment should involve trade-offs.

## 8.6 Repairs in flight versus at base

The right-side panel is intended to show component condition during
flight and may offer repair buttons when the player has the required
materials aboard. The exact scope of field repairs is not final.

At the base, the player should be able to repair, replace, fabricate,
and prepare satellites through station menus.

------------------------------------------------------------------------

# 9. Interface and visual direction

## 9.1 Application layout

The game is a standalone rectangular desktop application.

Intended layout: - Main orbital playfield on the left, approximately
square. - Fixed, tall information panel on the right. - Thin grey
separator lines. - Minimal terminal-like visual language. - Compact HUD
and readable text.

## 9.2 Style

-   Dark mode only. No light-mode option.
-   Black/charcoal background.
-   JetBrains Mono font.
-   8-bit / pixel-art retro visual style.
-   Restrained accent/status colours.
-   Thin grey dividers.
-   Minimal, functional, terminal-inspired UI.
-   CRT scanlines/flicker may be available as subtle optional effects,
    inspired by the Retro 82 Omarchy theme. They must not reduce
    readability.

## 9.3 Theme adaptation

-   The game should have a sensible default palette on any supported
    Arch system.
-   If running under Omarchy, it should be able to adapt accent colours
    to the active theme.
-   Aether/Omarchy palette integration is a compatibility feature, not a
    hard dependency.
-   The background should remain dark even if the accent palette
    changes.
-   Do not require Aether, Herdr, or Omarchy to run the standalone game.

The earlier discussion referenced the active Omarchy palette at
`~/.local/state/omarchy/current/theme/colors.toml`; verify the current
Omarchy implementation before relying on this path in code.

## 9.4 Right-side information panel

The panel changes based on context.

**When no route is selected:** - Show all satellite component
health/condition. - Display warnings, e.g. `SOLAR PANEL 1 - DAMAGED`. -
Show repair buttons if the player has the necessary materials. - The
flight computer may recommend materials to collect, if its CPU is
capable enough.

**When a route is selected:** - Show route information. - Estimated
salvage. - Danger/risk. - Fuel cost. - Prediction confidence.

## 9.5 Notifications

-   Compact, contextual, in-app toast notifications.
-   Herdr-style notification inspiration, but no requirement to install
    or run Herdr.
-   Notifications can appear near the upper-right of the game UI.
-   Keep them brief and avoid covering important playfield information.

------------------------------------------------------------------------

# 10. Difficulty, achievements, and discovery

## 10.1 Difficulty

-   Standard mode: mostly passive scoop collection.
-   Hard mode: active, timing-based crab-claw scoops.
-   Hard mode is selectable from the start.
-   More difficulty settings may be considered later, but are not
    currently specified.

## 10.2 Achievements and discoveries

The game should track: - Achievements. - Exploration discoveries. -
Easter eggs. - Recovered transmissions/data. - Mission logs. - Unusual
salvage finds. - Potentially milestones for repairs, construction, and
long-distance travel.

These should be accessible from the station menu. Exact achievement list
and progression are not yet defined.

------------------------------------------------------------------------

# 11. Technical direction and repository

## 11.1 Product direction

The primary product is a **standalone Qt Quick application** for Linux,
with Arch Linux/AUR as the first distribution target.

Omarchy compatibility is important, but the game must not be tied to the
top bar or require Quickshell to run.

An optional Quickshell plugin/integration may be developed later, after
the standalone game works.

## 11.2 Architectural principle

Keep the game simulation/engine separate from the UI and platform
integration.

Desired direction: - Shared game logic/model. - Standalone Qt Quick UI
and application entry point. - Optional Quickshell integration as a
separate shell/plugin layer later. - Avoid making the game dependent on
a top-bar widget lifecycle. - Keep the orbital simulation and game rules
testable independently of the UI.

## 11.3 Existing repository

Repository: `Hall-Alister/orbit`

Files inspected in the earlier project discussion: - `README.md` -
`DESIGN.md` - `GameView.qml` - `OrbitModel.js` - `BarWidget.qml` -
`Panel.qml` - `manifest.json`

Existing prototype structure: - `BarWidget.qml`: Omarchy/Quickshell
top-bar integration. - `Panel.qml`: Quickshell panel/window and
lifecycle. - `GameView.qml`: Canvas rendering, HUD, keyboard controls,
timer. - `OrbitModel.js`: physics, orbital debris, salvage, components,
damage, and assembly. - `manifest.json`: Omarchy plugin registration.

The existing `OrbitModel.js` is relatively independent and may be useful
as a starting point. The current UI/lifecycle is Quickshell-oriented and
should not dictate the final standalone architecture.

The prototype already contains ideas/mechanics such as: - 2D orbital
movement and gravity/inertia. - Keyboard thrust. - Fuel/battery. -
Collectible debris, salvage, and fuel. - Component types. - Component
condition/mass/rarity. - Collision damage and hull health. - Satellite
assembly. - Earth/Mars transfer.

These are prototype features, not all final design decisions. Review the
current repository before implementation; do not assume the code has not
changed since the last inspection.

## 11.4 Packaging

-   Arch/AUR is the first intended distribution target.
-   Standalone Qt Quick app.
-   Omarchy integration is optional and should not be a runtime
    dependency.
-   A future AUR package should install the standalone application
    cleanly.
-   The exact Qt version, build system, package dependencies, asset
    pipeline, and release process remain to be decided.

------------------------------------------------------------------------

# 12. Confirmed decisions at a glance

The following are the current agreed design decisions:

1.  Working title: **Orbit Janitor**.
2.  Standalone Linux desktop application; Arch/AUR first.
3.  Omarchy-compatible, but not tied to the top bar.
4.  Optional Quickshell integration later.
5.  2D top-down orbital map with Earth central.
6.  Retro, dark, terminal-inspired, 8-bit/pixel-art style.
7.  Dark mode only; JetBrains Mono; restrained accents and thin
    separators.
8.  Main playfield left; fixed tall information panel right.
9.  Flight is continuous along an orbital trajectory, with inertia.
10. A/D or H/L lateral steering; W/S are not normal flight controls.
11. Orbital altitude changes through route selection/plotting.
12. Shift + left/right browses computer-generated route suggestions.
13. Enter commits a selected route; Escape cancels.
14. P enters custom plotting mode.
15. W/A/D moves plotting cursor; Enter places waypoints; Enter twice
    finalises.
16. Fuel is budgeted as waypoints are placed; retain evasive reserve.
17. Arcade-first physics with recognisable Newtonian/inertial ideas, not
    a full simulator.
18. Both computer-generated recommendations and manual route plotting.
19. Computer prediction quality depends on CPU quality/condition.
20. Default salvage is mostly passive scoop capture.
21. Hard mode uses timed active crab-claw scoops and is available from
    the beginning.
22. Large objects require multiple passes to salvage.
23. Component rarity, quality, and condition are distinct.
24. Components have mass and affect performance.
25. Satellite can be repaired, upgraded, and built from recovered
    components/materials.
26. Multiple satellites can be owned in a hangar, but one active
    expedition at a time.
27. Station is an abandoned orbital maintenance base and menu hub, not a
    walkable level.
28. Docking ends flight and opens the station menu.
29. Save progress by returning to the base and saving.
30. Quitting without docking loses the active satellite and expedition;
    last station save remains.
31. Satellite failure creates recoverable debris, not automatic return.
32. Recovery requires another expedition, search, and potentially
    multiple salvage passes.
33. CPU quality affects lost-satellite location estimates.
34. Campaign failure occurs if the orbital base loses the
    power/essential systems needed to remain operational.
35. The base itself needs solar power and maintenance.
36. Base is effectively a datacentre/maintenance hub; commercial orbital
    infrastructure can be satirised.
37. Humanity appears to have disappeared from Earth; a human colony
    survives on Titan.
38. The long-term objective is to reach Titan and make contact.
39. Mars may be an optional/intermediate destination, not the colony
    location.
40. Flight computer is irritated, dry, sarcastic, occasionally hostile;
    its development is subtle.
41. Contextual toast notifications, mission logs, discoveries, and
    Easter eggs.
42. No coding/build work until the design phase is complete and the user
    explicitly says to proceed.

------------------------------------------------------------------------

# 13. Open design questions

These are unresolved. Do not silently invent answers; discuss them with
the user when relevant.

## Campaign/base systems

-   What exact systems does the orbital base require to remain
    operational?
-   Is base power a single shared pool or are solar generation,
    batteries, and consumers modelled separately?
-   Does the base have its own component condition/repair system?
-   What happens when base power falls below a threshold: warnings,
    degraded services, emergency mode, or immediate campaign failure?
-   Is there a grace period to recover from a power failure?
-   Does docking auto-save, or does the player explicitly select Save
    after docking?
-   Is campaign time advancing while the player is away on an
    expedition, and if so, how does base degradation work?

## Expedition failure and unsaved progress

-   When quitting without docking, is the active satellite always
    permanently lost, even if it was close to the base?
-   Is the expedition's cargo entirely lost, or can some of it remain in
    the orbital debris field?
-   Does the base continue to age/degrade while the application is
    closed?
-   Is the last station save a full snapshot, or does the campaign
    continue to evolve from that point?

## Flight and navigation

-   Exact movement model and units.
-   How is lateral steering represented visually?
-   How are route options generated?
-   How does the player see and manage fuel reserve?
-   What limits custom waypoint count: CPU capability, fuel, or both?
-   What happens if a custom trajectory is physically impossible or
    intersects a hazard?
-   How does the player escape a bad orbit or recover from insufficient
    fuel?

## Salvage and components

-   Exact list of salvage resources and component slots.
-   Whether components have size/compatibility constraints.
-   How flexible satellite construction should be.
-   Whether field repairs are allowed and what materials they require.
-   Whether salvage is automatically stored in cargo or limited by
    scoop/cargo capacity.
-   How component damage is calculated.

## Narrative

-   What caused humanity's disappearance or silence?
-   Why does the Titan colony survive?
-   What is the exact role of the teenager's transmission?
-   What does the flight computer know, suspect, or misunderstand at
    each stage?
-   What is the ending and what remains playable afterward?

## Interface and technical implementation

-   Exact window size/responsiveness and playfield dimensions.
-   Final palette and animation details.
-   Exact Qt version and build tooling.
-   Asset format and pixel-art workflow.
-   AUR packaging approach.
-   Whether controller support is needed.
-   Whether the optional Quickshell plugin should share a process or
    communicate with the standalone game.

------------------------------------------------------------------------

# 14. Design principles and guardrails

Use these principles when making future decisions:

1.  **Do not turn it into a generic space shooter.** The core loop is
    orbital maintenance, salvage, navigation, and survival.
2.  **Keep the orbital physics legible.** Real physical ideas should
    create interesting choices, not a punishing simulator.
3.  **Make resources matter.** Mass, fuel, power, component condition,
    and CPU capability should affect decisions.
4.  **Make failure consequential but playable.** Losing a satellite
    should create a recovery challenge. Losing the base should threaten
    the campaign.
5.  **Keep the base important.** The orbital base is the persistent
    anchor of the campaign and must be maintained.
6.  **Let the environment tell the story.** Discoveries and
    transmissions should gradually reveal the world.
7.  **Keep the computer's voice distinctive.** Irritated, intelligent,
    dry, and occasionally hostile; never a generic cheerful assistant.
8.  **Do not make the character arc sentimental too quickly.** Change
    should be gradual and understated.
9.  **Preserve a clean platform architecture.** Standalone Qt Quick is
    primary; Quickshell is optional integration.
10. **Do not add features just because they sound impressive.** Each
    feature should support the core loop or narrative.
11. **Do not begin implementation prematurely.** The user wants to
    finish collaborative design first, then move to code.
12. **Treat this document as a living specification.** When a decision
    changes, update the relevant section and the confirmed-decision
    list.

------------------------------------------------------------------------

# 15. Collaboration instructions for future ChatGPT sessions

When continuing this project:

-   Read this document first.
-   Treat the "Confirmed decisions" section as the current baseline.
-   Treat the "Open design questions" section as unresolved.
-   Do not ask the user to repeat decisions already captured here.
-   Ask one high-value question at a time when further design input is
    needed.
-   Explain trade-offs clearly, but do not overwhelm the user with a
    huge questionnaire.
-   The user wants to collaborate on the design and retain ownership of
    the creative decisions. Do not write the whole game design on their
    behalf without discussion.
-   Do not jump to code, repository edits, or build tooling until the
    user explicitly says the design is ready.
-   When coding is authorised, inspect the current repository state
    first. Reuse good existing logic where appropriate, but do not let
    the old Quickshell-first structure constrain the standalone design.
-   Keep the project name Orbit Janitor unless the user changes it.
-   Avoid generic, corny humour and overly friendly AI dialogue in the
    game itself.

------------------------------------------------------------------------

# 16. Change log

## Initial continuity document

-   Consolidated the decisions made during the Orbit Janitor design
    conversation.
-   Confirmed that quitting an undocked expedition loses the active
    satellite and expedition.
-   Clarified that satellite loss is not campaign failure: the satellite
    becomes debris and can potentially be recovered.
-   Clarified that campaign failure is tied to maintaining the orbital
    base, including its power generation and solar panels.
-   Added the orbital base as an abandoned datacentre/maintenance hub
    with potential satirical commercial orbital infrastructure.
-   Preserved Titan as the location of the surviving human colony and
    the long-term destination.