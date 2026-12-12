# Game systems: readiness tracker

Kept by the GAME_SYSTEMS session (owner's instruction 2026-12-05: "get all game systems ready"). A system is **ready**
when it works, an automated test covers it, and nothing in "Known issues" blocks it. Test names below are the step
text in `Source/LAST_OUT/Test/*` (multiplayer suite: `Tools/RunMultiplayerTest.ps1`, 579 steps; unit tests:
`LOTests.cpp`, 19; State: `Tools/RunStateTest.ps1`).

## Status

| System | Code | Tested by | Gaps before "ready" |
|---|---|---|---|
| Roles: Settler, Raider (mask), BLUEFOR | `LOCharacter`, `LOPlayerState`, `ALOGameMode::CanDamage` | M1 steps; unit `LastOut.Rules.SafeZoneDamage` | - |
| Robberies, contested loot, extraction | `LOGameMode`, `World/*` | M2-M5, G, H, X; unit "Full grid refuses"; S "a Settler cannot take dropped goods" | - |
| Building loot spots (shelves, containers in every island building) | `Tools/lo_loot_spots.py`, `ALOSupplyTarget::bNearbyOnly` | `-LOLootShots` shots; Routes loot steps | 2075 spots; looting one in play is covered by the landmark steps only |
| Death, respawn, kit loss | `LOCharacter`, `LOGameMode` | M4, S ("S dies with the kit and the loot", "S recovers loot and the dropped kit"), W | - |
| BLUEFOR shifts, evidence, salary | `LOGameMode` | S steps | - |
| Arrest, cuffs, seizure | `LOCharacter`, `LOGameModeMoney` | A steps | - |
| Selling, fences, cash piles | `LOGameModeMoney`, `LOCashPile` | M6, S fence | Masked selling only tested once; by-hand check open |
| Money loop: bank, ATM, laundering, Cash Stash | `LOGameModeMoney` | B, O, P | - |
| Casino: roulette, blackjack | `LOGameModeMoney` | P | - |
| Barter door, keys, vault drill | `World/*` | P, K, H, V | - |
| Travel, instances, Return as Settler | `LOGameMode`, `Net/*` | M6, P, S | Test matchmaking only: two players can land on different copies |
| State service, saves | `Net/LOStateService`, `LOStateClient` | State test; P "a failed save changes nothing", "item stored once saves work again" | - |
| Disconnect, crash, timeout | `LOGameMode` | M5 rejoin; CrashRejoin (client process killed, server times it out) | - |
| Parties, clans | `Profile/LOSocial` | G steps; unit `LastOut.Social` (clan create, tag, invite, promote, leave, inherit, plot access) | - |
| Outskirts: plots, workshop, storage, House Plan, fences, depots | `LOGameModeWorld`, `LOBase`, `LOInfra` | O, R, T steps | - |
| Vehicles, trunk, run-overs, roadblocks | `LOVehicle`, `LORoadblock` | V, K, C steps | Cargo case limit (`CargoCases`) not stepped yet |
| Security: cameras, panels, alarms | `LOSecurity`, `LOGameModeAlarms`, `ALOAlarmBell` | S camera steps; Sentry "the alarm reaches the player" | Bell sound and local alert on a store robbery not stepped (only logged: "ALARM Freight Cage 7 ... 1 heard") |
| Guards at vaults and the outpost | `World/LOGuard` | Sentry steps 14-18 (spot, fire, alarm, shot down, drops kit) | Bunker guards and BLUEFOR grudge not stepped; by-eye check of patrols open |
| Aim, sights, crouch, gun-down rules | `LOCharacter` (`GetSpreadScale`, `CanShootNow`) | Sentry steps 3-13 | Sights need a `Sight` socket on each gun (BOSS) |
| Mask-up delay, heat | `LOGameMode::RequestMask`, `AddHeat` | M1, heat steps | Mask delay built (`MaskSeconds`, second press cancels); a mask-on animation is art |
| Weapons, ammo, reload | `LOCharacter`, `LOTestGear` | W steps | Combat feel by hand open |
| Kit items (Med Kit, Rations) | `LOGameMode::UseItem` | unit test for kit value | Med Kit heals 50; Rations heal 15 (P steps "a ration is refused at full health", "eating a ration heals a little") and make Med Kits at the workshop. Free kit items sell for nothing on purpose. Gear page Use button for Rations added by UI session |
| Identity, profile store | `Profile/*` | - | Test identity (`?PlayerKey=`) and JSON store are test-only; need platform ID and a real store before release |

## Order of work

1. Baseline: done 2026-12-05, all green (see log).
2. Test gaps: closed 2026-12-05.
3. Kit items: rations edible (done, needs a test step and the UI Use button).
4. ROB RUN match (owner, 2026-12-05): check each crime mechanic against `LAST_OUT_ROBRUN_REFERENCE.md`. Already in: mask delay,
   heat, alarms and cameras, police pulling the vault drill, surrender, run-over jail. Still open: filling Raven's Gate from
   other servers, and the tracker's test gaps.
5. Release-only parts (platform identity, real profile store) when the owner picks the platform.

## Log

- 2026-12-05: tracker written from `LAST_OUT_PROGRESS.md` ("Unverified", "Known issues") and the test step lists.
- 2026-12-05: starter-kit loss on death is already covered by the S scenario; Rations can now be eaten for 15 health.
- 2026-12-05: baseline on the current tree: multiplayer 573/573 (22 scenarios), Perch 56/56 with the ration steps, State passed,
  downtown 51/51, unit tests 18/18.
- 2026-12-05: safe-zone damage unit test (9 cases) and the Settler-at-a-ground-container step added, both pass. Re-run on UI_INVENTORY's
  new key rooms: all 22 scenarios, downtown 51/51, unit 19/19. `RunMultiplayerTest.ps1 -Only A,B` used to pass with no clients; fixed.
- 2026-12-05: save failure and retry tested in P (new `ServerTestFailSaves` hook); timeouts and clans were already covered. Perch 57/57.
- 2026-12-05: cash pile amount and Return as Settler notice fixed; building loot spots in every island building
  (2075); Routes counts loot dropped beside a full bag. Multiplayer 579/579, downtown 51/51, unit 19/19.
- 2026-12-06: hub-start fix (Raider, Shift, ShiftMate green again); aim, sights, crouch, gun-down rules; guards;
  building alarms; trunk cargo limits; anti-farm off in scripted tests (Sneak green). New Sentry scenario 18/18.
  Multiplayer 579/579 in the other 22, downtown 51/51, unit 21/21.
- 2026-12-07: Sentry fights the lone road guard standing (3/3 on the solid-furniture map); cargo limit
  moved to LOSettlement::CargoFits with unit test Vehicles.CargoCases. Unit 22/22.
- 2026-12-11: alarm bells strobe the tagged Command Key beacons red until the last bell stops; new IsleLoot
  scenario (bunker green key door, outpost crate) 12/12; Sentry 20/20 with the beacon check.
- 2026-12-11: sights eye falls back to just over a gun without a Sight socket (stock sidearm, the six
  weapon-pack SMGs and rifles); Gear checks sights with a real Wasp1 in hand, 47/47.
- 2026-12-11: down the sights the gun is held up to the camera (sight point ahead of the eye, barrel along the
  view, body hidden for the owner; sidearm 40 cm, long gun 18 cm); item row SightOffset for weapon-pack guns; Gear checks the sight against the rendered view (<0.1 deg), 50/50.
- 2026-12-11: swimming. The sea comes from the map's sea meshes (World/LOWater, no volumes placed); open water
  only, ground and tunnels under the sea level stay dry. ULOMovement swims (sprint faster, Ctrl dives, Space
  surfaces), 20 s of breath then drowning, no guns in the water, swim pose in LOBody. Swim 15/15.
- 2026-12-11: background people can be shot (60 hp; safe ground and Settlers as for players). A kill adds Heat
  (1.5 bystander, 1.0 security), drops the "Npc<Kind>" loot bag, the body lies 60 s, back on the route after
  5 min. NPCs replicate dormant and always relevant. NpcKill 14/14; Raider, Bluefor, Sentry, Swim, Walker, Heist green.
- 2026-12-11: screenshot runs (-LOShots=) without a PlayerKey use the shot_preview profile, never Guest1.
- 2026-12-11: IsleLoot counts loot left in a spot (full bag) as a payout; 15/15 twice on the map with FOB buildings.
- 2026-12-11: safe area (FOB Bravo and Bravo Town) replaces Black Perch. Settlers arrive at SafeStart starts.
  ALOSafeGate fades the player out, then moves them (or a driver's vehicle with its riders) to the far marker
  on the same map. Rook is gone: ALOSafeDesk supply / Cash Stash / unlock board terminals do his jobs. The
  intake tattoo (?Tattoo=) is given once and worn as a patch. Test "Safe" replaces "Perch".
  Tests on BOSS's safe-area map: Gear 50/50, Shift 27/27, ShiftMate 13/13, Raider 48/48, Bluefor 16/16,
  IsleLoot 12/12 (Bravo Town safe dropped), unit tests 22/22. Safe stops at 19/56: the FOBBravo zone inside
  the wall still allows masks; the zone data fix is BOSS's.
- 2026-12-12: tests moved to the new map (safe zone = FOB compound, Gate City on the old block). Stations are
  picked nearest the player (compound and city both have them); Routes walks the new city; Downtown retired;
  test servers travel between slice copies; NPC body bags are not counted as player drops, and an empty body
  rerolls its pockets. Full suite green (28 scenarios), unit tests 22/22. PlayLocal passes -LOHubStarts.
