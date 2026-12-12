# LAST OUT: release plan

Written 2026-12-03 from the owner's release guideline. Keeps every earlier decision: State + instances, BLUEFOR,
Outskirts persistent per State, city and hub instanced, separate levels per instance, no ROB RUN assets.
"Ashford Reach" is the owner's name for the central high-loot area: the city (map `L_RavensGate_Slice`, location id
`RavensGate`). Players see "Ashford Reach"; internal ids stay as they are so saves and tools keep working.

## Project structure

| Area | Where | State |
|---|---|---|
| State service (saves, copies, matchmaking) | `Source/LAST_OUT/Net/LOStateService.*`, `LOStateClient.*` | Done, tested (`Tools/RunStateTest.ps1`) |
| Game rules, travel, sessions | `Game/LOGameMode.*`, `Game/LOFrontEnd.*` | Done |
| Profiles, inventory, parties, clans | `Profile/*` | Done |
| Players: movement, weapons, body, arrest, ragdoll, signs | `Player/*` | Done |
| World: robberies, doors, security, plots, vehicles | `World/*` | Done; downtown added |
| UI: menus, HUD, icons, crosshairs | `UI/*` (Slate, `LOStyle`) | Done; polish ongoing |
| Maps (built by script) | `Tools/build_content.py` + `lo_*.py` | Done; Ashford Reach downtown added |
| Tests | `Source/LAST_OUT/Test/*`, `Tools/Run*.ps1` | 53-step suite, State test, unit tests |

Maps (separate levels, each its own server process):
- `L_FrontEnd` (menu) and `L_Opening` (intake): client only.
- `L_BlackPerch`: retired 2026-12-12. Players now arrive in the safe zone on Raven's Gate: the FOB Bravo compound
  (casino, gear-up terminals, motor pool), left through the gates in its fence. Everything outside it is crime ground.
- `L_RavensGate_Slice`: **Ashford Reach**, war zone. Instanced, 20 a copy. Since 2026-12-12 the old walled block is a
  street-grid city (`lo_newcity.py`: PD, robbable shops, clinic, yard, motor pool), and the Road Out is gone.
- `L_Outskirts`: plots, territory, Sales Centers. One per State, data on the State.

## Guideline check

| Required | Status |
|---|---|
| Hybrid State + instance networking | Done: State process, copies opened/closed on demand |
| Party cohesion on instance entry | Done: party copy first, +4 slack, 60 s held seats |
| Persistent data only on the State | Done: profiles, world (plots, Sales Centers), groups are State documents |
| Separate levels for instances | Done |
| Dedicated-server ready | **Blocked by the engine install** (see P1) |
| Character customization | Done: body, skin, face marks, style; realistic male body |
| Inventory, looting, extraction | Done |
| Base / plot ownership | Done (Outskirts) |
| Arrest: kneel, hands behind back, cuffs | Done |
| Death: limp + full ragdoll | Done |
| Hand gestures | Done: thumbs up/down, wave, point, stop |
| Crosshairs | Done: styles in settings |
| Suppressed fire sounds | Done: Mk3 pistol/SMG/rifle suppressed shots |
| Clean modern UI, full icon set | Done in style; icon audit in P4 |
| Polished art, roads, lighting | Roads/materials/lighting graded; downtown interiors added |

## Priority order

**P0 Downtown finish. Done 2026-12-03.** `Tools/RunDowntownTest.ps1` walks every door and stair: 42/42.

**P1 Dedicated servers (release blocker).**
- The installed UE 5.8 (Epic Launcher) cannot build a Server target; that needs the source build from GitHub
  (owner links their Epic account to GitHub, downloads, builds once). Until then servers run as `UnrealEditor-Cmd -server`.
- Code side done: `LAST_OUTServer.Target.cs`; State spawns its copies with whatever executable it runs as.
- State key done: `-LOStateKey=` / `LO_STATE_KEY`; saves and server routes refuse callers without it.
- Still to do when hosting: put the real State address in the shipped server list (`FLOServerEntry::State`).

**P2 Ashford Reach.** Done for travel board, HUD and menus, and a rooftop "ASHFORD REACH" sign.

**P3 Content.** More robbery tiers in the downtown (done: tills, shelves, safes, keyed server room, strongroom).
Done 2026-12-03: money loop (house laundering desk, Ashford Savings bank counter, ATMs, arrest seizes 25% of cash),
roulette table in Black Perch (chips seized like cash), barter door in Black Perch (goods + cash for keys, drill,
decoder, breach charge, hack tablet, red fuse), house wardrobe (hair and clothes).
Done 2026-12-04: Underworks key rooms (green storeroom, purple strongroom, gold bullion room with the red fuse
safe; the key stays in the lock), Operation Board in every house (8 lifetime feats + centre mask, cosmetics and
Infamy kept through wipes), blackjack table in Black Perch (shares the chips), board masks wearable.
Walk-in BLUEFOR station in Raven's Gate (caged counter, duty officer, registration window).
Placed vault drill: runs on its own, alarm heard city-wide, BLUEFOR can take it off.
Board charms, patch, tattoo and gold livery can be shown.
Road out east: gate, highway, BLUEFOR checkpoint gantry, state line exit (Raiders extract by driving or walking over it); BLUEFOR roadblock and spike strip kit.
Coast road exits north and south out of Raven's Bay, each with a checkpoint gantry and state line.
Sales pay out as a cash pile on the ground (seller 1.5 s, Raiders can grab it, BLUEFOR can seize it).
Smuggler's van in the Outskirts: buys cargo cases from residents, bonus per territory held.
Sell points move: each server puts its two Fences on random picks from seven sell spots.
House windows: a sash window in each side wall, opened from inside only; shut glass stops shots.
Cash Stash at Rook: \ stacks in a 6-wide grid, one row to start, more rows bought; safe from arrests.
Infrastructure depots in the Outskirts: Armoury, Quartermaster and Field Lab dealt onto 3 of 6 sites per world; nearby houses get cheaper gear or faster workshops.
Big map on N: the whole district from above with names, your house, car, party, depots, sell points and jobs.
Blinds on T2/T3 house windows: a cord inside pulls them down so nobody outside can see in; they never stop bullets.
Yard fences: HESCO (free), barbed wire that cuts whoever hops it (T2+), concrete wall (T3).
Art pass 1: scanned surfaces with grime, rain streaks, dust and chipped paint everywhere; military colour grade; Blender sandbags, HESCO, Jersey barriers, drums, crates and tyres.
House Plan: slot crates into a wall blueprint (furniture, containers, racks; more slots per tier) for more storage and a faster workshop.
Art pass 2 (2026-12-05), matching the owner's screenshots: bright warm high-key grade, photo-shaped clean surfaces (asphalt, brick, stucco, concrete, painted-metal containers, wood, sand), golden sand ground, red mesas on the horizon, dry yellow scrub, pack cars (hatchback/SUV/pickup) instead of blocky ones, casino tables remodelled, female in tank top and shorts.
Art pass 2b: warm house interior (wallpaper, skirting, honey boards, rug, board ceiling), corrugated siding outside, new planning whiteboard, desert rocks and yellow scrub everywhere, far fewer stains, cars in mixed paint colours.
Still to match the screenshots: bed with teal bedding and lamps, corrugated house roof, chain-link look.
Next: club stage (later).

**P4 UI and icons.** Audit every icon use; one consistent set for inventory, map, roles, actions, status effects.

**P5 Performance.** Downtown adds about 2,700 actors: measure, then merge static boxes per building if needed.

**P6 Release.** Package, Steam depots (owner's account), store page art from in-game pictures, wipe policy.
