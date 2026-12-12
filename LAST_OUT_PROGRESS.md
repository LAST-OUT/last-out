# LAST OUT progress

Last updated: 2026-12-04 (local time)

## 2026-12-12 (BOSS): smaller safe zone (FOB compound) and a new city on the old slice

- Owner: "we can make smaller just a casino a armor to gear up at and get a vehicle the rest is all crime related".
  `lo_safe.py` (`LO_SafeArea6`): the safe zone is now the FOB Bravo compound only. The big wall, its two bridge
  gates and the North Plaza are gone, and trees are back on their ground (130 trees, 347 tufts, once). A fade gate
  (`SM_LO_FobGate`) stands in each fence gap, north and south. The casino with roulette, blackjack and the barter
  door, the quartermaster row (kit, Cash Stash, board) and the lockers are on a paved square where the barracks
  were; the armory and hangars are unchanged, and there is a new `FOB_MotorPool` on the apron. Bravo Town is crime
  ground again.
- Owner: "this whole sections needs to be removed and replaced with city life like the rest. and this road block",
  "add city life there and PD ect". New `Tools/lo_newcity.py` (`LO_NewCity4`) clears the old walled block
  (3954 actors: Core, Belt, Reach, downtown, Underworks, Spire, station, BLUEFOR base) and the Road Out; the Harbour
  Exchange on the waterfront is kept whole (vault links checked). Older layers
  keep their done-tags on a marker, so they don't rebuild. It lays a street grid joined to the island roads and adds:
  police department (Duty terminal, holding cell, Bluefor starts), bank square at the Harbour Exchange (the bank,
  heist unchanged), market (market terminal, Outfitter), jeweller, pharmacy, liquor, electronics and a gas kiosk
  (all robbable), clinic (medical post), freight yard (Test1-3 targets, fence), motor pool with a green-key
  storeroom, 5 sell spots, 71 walk-in buildings, people, palms, lamps and cars. Zone "GateCity" (PvP, masks).
  For the test servers: 6 plain Settler starts by the market, and an alarm panel and camera on Test1 and Test2.
  `lo_isle_rooms` (`LO_IsleRooms8`) furnishes the new buildings. GAME_SYSTEMS' full suite passes on the combined map.

## 2026-12-12 (LOOT_Valubles): Bravo Town shop safes back, shelves in the new city

- The safe zone is now only the FOB compound, so Bravo Town is crime ground again and the owner said yes to both:
  `add_town_safes` is back (6 safes, rows TownSafe*, DT_Objectives 47 rows). New
  `lo_loot_spots.add_city_spots` (`LO_CitySpots1`) runs after lo_newcity and fills the 71 City/Blocks buildings:
  349 shelves and containers (FlatStash 234, TechShelf 34, PharmacyShelf 25, ShopTill 22, FuelDepot 18,
  LiquorShelf 16). The city's shops, PD, clinic, yard and gas keep BOSS's own loot. `loot_tiers.py` now stubs
  lo_newcity. Tier check: 47 spots, 0 issues; unit tests OK. Not run: RunDowntownTest (the script is deleted).

## 2026-12-11 (LOOT_Valubles): Bravo Town shop safes taken out

- Bravo Town is now inside the safe area (no masks), so the safes could not be robbed. The owner chose to take them
  out: the safe area stays fully safe and robbing happens outside the wall. `lo_isle_loot.remove_town_safes` replaces
  add_town_safes: it removed the 6 safes and their marker and dropped the 6 TownSafe* rows from DT_Objectives
  (BOSS's build_content run: "7 actors, 6 rows"). `lo_loot_pools.TOWN_SAFES` is gone. Tier check: 41 spots, 0 issues.

## 2026-12-12 (BOSS): the walled safe area on Raven's Gate; Black Perch retired

- Owner's change: a safe area on the main map with shops, Rook gone, blackjack and roulette moved there, a big gate
  out. New `Tools/lo_safe.py` (`LO_SafeArea2`): a 9 m concrete wall round FOB Bravo, Bravo Town and the ring road;
  a big gate on each bridge road (towers, closed steel leaves, "FOB BRAVO - SAFE ZONE"); the North Plaza with a
  casino hall (roulette and blackjack with croupiers), a quartermaster row and a locker shed; 8 SafeStart spawns;
  a SafeArea zone (no PvP, no masks) over the whole walled area, which was Wilds (PvP) outside the compound.
- `place_stations()` puts GAME_SYSTEMS' gate actors (fade, then the far side) and desks (kit, Cash Stash, board),
  a locker and the barter door on the markers once those classes are built.
- Black Perch is no longer built (`build_content.py`: map, Rook, Perch casino and barter steps removed).
- Intake tattoo patches: SM_LO_PatchRaven / Key / Compass / Serpent (`lo_gear.intake_patches`).

## 2026-12-12 (BOSS): real buildings at FOB Bravo

- New `Tools/lo_fob.py` (`LO_FobBravo2`, folder Islands/FOBBuildings), meshes from `build_art.py`, placed by
  `build_content.py` after the town. It removes the add_fob placeholder boxes for the armory, the mission terminal
  and the vehicle depot, and puts in a walk-in armory bunker (roll-up bay door, porch, racks, warm lights), a
  two-storey command post behind the Duty terminal (stairs to the roof, radio mast) and three open hangars.
- No station moved; no loot spots (safe ground). Checked in shots from the gate, the yard and inside.

## 2026-12-11 (LOOT_Valubles): loot on dead NPCs

- Owner: "add so NPC are killable and lootable". Body rows in `lo_loot_pools.GUARDS`, named "Npc" + ALOAmbientNpc Kind
  (agreed with GAME_SYSTEMS, NpcSettler the fallback): NpcSettler ~$80 (pocket items, rare watch or notes), NpcWorker
  ~$77 (tools and parts), NpcGuard ~$56 (ammo, meds). Kept well under a raid. Guard rows checked: $183 / $336.
- Tests: build_content -LORebuildData clean (DT_Objectives 47 rows), downtown 51/51, unit OK, tier check 0.

## 2026-12-11 (LOOT_Valubles): a back-room safe in each Bravo Town shop

- Owner OK'd robbing the safe-zone shops. `lo_loot_pools.TOWN_SAFES`: six rows TownSafeGun/Pawn/Clinic/Hardware/
  Clothes/Food, cash in each plus the shop's trade; average raid Pawn $570, Gun $545, Hardware $299, Clothes $254,
  Clinic $228, Food $140. Pools and anti-farm apply.
- `lo_isle_loot.add_town_safes` (tag LO_IsleTownSafes1): against each shop's back wall, 544 cm from the counter,
  clear of the stairs and shelves, facing the door. A raid rings the shop's local alarm (existing supply-target bell).
- Tests: build_content -LORebuildData clean (DT_Objectives 44 rows), downtown 51/51, unit 11/11, tier check 0.

## 2026-12-07 (LOOT_Valubles): outpost loot behind the Command Key guards

- `lo_isle_loot.add_outpost_loot` (tag LO_IsleOutpostLoot1): 6 spots, one behind each of six sandbag nests
  on the Command Key patrol roads, on the side away from the beat, alternating crate (BunkerCache) and gun rack
  (MilitaryPost). Existing spot ids, so anti-farm and pools apply; no new data rows.
- Tests: build_content clean (map check 0 errors), downtown 51/51, unit 11/11, source checks pass.

## 2026-12-12 (UI_INVENTORY): safe-area UI, intake cutscene and tattoo pick

- Rook's page is now the safe area's supply terminal page (starter kit, locker, board, Cash Stash); "Back to Rook"
  is "Leave". Black Perch is off the travel board, and menu text points to North Plaza / the safe area. The State
  join asks for "RavensGate".
- Big map: NORTH GATE / SOUTH GATE labels at every zoom; marks for the supply desks, lockers, casino tables and
  barter door.
- L_Opening plays itself as a cutscene (Space skips) and ends on four tattoo cards from LOBoard::IntakeTattoos. The
  pick is saved as IntakeTattoo and sent as ?Tattoo= on join. Tools/loot_tiers.py now loads lo_safe.
- Checked: build OK; -LOFrontAuto run picked PatchKey, join URL carried it; map shots. Not checked: a real join
  wearing the patch (GAME_SYSTEMS' Safe test); cards show an initial, not patch art.

## 2026-12-11 (UI_INVENTORY): breath bar for swimming

- Ten air squares over the hotbar, shown only while `ALOCharacter::Breath` is below `MaxBreath` (GAME_SYSTEMS'
  swimming): "AIR" under water, "BREATHING" while it refills, red and blinking under 25%. Shot tour page `Breath`.
- Checked: build OK, shot at 20% air. Not checked: the bar during a real dive.

## 2026-12-11 (UI_INVENTORY): crosshair and Bravo Town purchase checked in play

- Shot tour pages `Hip`, `Aim`, `Sights` (Raider, gun held each way) and `ShopBuy` (walk to the map-placed Bravo Town
  Gun Store counter and buy gun oil through `ServerShop`).
- Checked: hip ticks, tighter warm ticks while aiming, dot only down the sights. The sights dot was 1-2 px at 720p,
  so it is now about 2.5x larger with a dark rim. Purchase: `SHOP BUY Guest1 GunStore GunOil ok=1`, $150 taken,
  counter stock 4 -> 3, Gun Store page open at the counter. Build OK.
- Not fixed here: down the sights the character's hands hold no gun (BOSS and GAME_SYSTEMS are on it with the
  Sight sockets).

## 2026-12-06 (UI_INVENTORY): street shops, interactive map, loot window, alarm banners, crosshair

- **Shops:** `ALOShopCounter` (World/LOShopCounter) opens a SHOP page with its own stock table (`DT_Shops`, built
  from `Tools/lo_shops.py`): Gun Store, Clinic, Hardware, Pawn Shop, Outfitters, General Store; tier 0-1 lines only,
  licensed lines need the same Logistics unlock as the Black Market. Stock runs out and refills every 15 min. The
  Pawn Shop also buys clean goods at 55% of value; hot, issued, starter and equipped items are refused. Purchases go
  through `LOShops::Trade` with ledger ids, so a repeated request never charges twice. BOSS placed six counters in
  Bravo Town.
- **Map (N):** wheel zoom (x1-x6 about the pointer), drag to move, right click sets a waypoint (snaps to exits and
  stations; click it again to clear), Space centres on you. Place names show from x1.9; shops, alarms and the
  waypoint are pinned; the waypoint also shows on the minimap and compass and clears within 15 m.
- **Loot window:** searching a container opens its grid next to your bag; click items across, Take All. Drop
  button on the gear page.
- **Alarms:** `ClientAlarm` drives a flashing red banner ("ALARM //" or "SERVER ALERT //", place and distance)
  plus compass, minimap and map pins; GAME_SYSTEMS rings them from robberies and vaults.
- **Crosshair:** gap follows `GetSpreadScale` (move, crouch, aim, sights), dot only down the sights, warm while
  aiming, grey while you can't fire. Controls list gains crouch, aim and sights. Vehicle cards show cargo cases.
- Checked: editor build OK, DT_Shops 36 rows, unit tests 21/21 (incl. `LastOut.Shops.Buy/Sell`, GAME_SYSTEMS'
  run), multiplayer suite passed after the counter sign fix, HUD shots of banner, map zoom, loot, gear, Gun Store
  and Pawn sell. Not checked: the crosshair in a shot, a purchase at a Bravo Town counter in play. The big map
  now spans all three landmasses (span cap 2.4 km, 4096 picture when zoomed out); labels no longer overlap.

## 2026-12-06 (LOOT_Valubles): anti-farm loot data, guard drops, shop price review

- DT_Objectives rebuilt with GAME_SYSTEMS' anti-farm fields on all 31 pooled spots (`lo_loot_pools.anti_farm`):
  a few weighted picks per search, restock x0.75-1.5, 25% of restocks picked clean, half picks on a repeat raid by
  the same player within 30 min. Vault and key-room rows are exempt.
- Guard drop rows `GuardOutpost` and `GuardVault` (kit only: ammo, meds, plates, sometimes a gun or key; ~180 and
  ~340 a body), with the military pool. Tier check: spots 38, source checks 0.
- Shop review for UI_INVENTORY: every line 1.6-2.3x value and dearer than the Black Market; tier-2 lines and five
  missing unlocks fixed in `lo_shops.py` by UI_INVENTORY.
- Tests: downtown 51/51, unit 11/11. Multiplayer: Sneak 12 failed on the new restock timing until GAME_SYSTEMS
  turned anti-farm off under test hooks; its full run then passed (Sneak 17/17).

## 2026-12-06 (GAME_SYSTEMS): aim and sights, crouch, guards, building alarms, cargo limits

- Owner's TODO (project/todo-2026-12-06.md), GAME_SYSTEMS share. All server-checked:
  - No firing while sprinting or in the air (`ALOCharacter::CanShootNow`). Left Ctrl toggles crouch (crouched pose,
    shots x0.7 spread).
  - Hold right mouse to aim over the shoulder (closer camera, narrower view, walk speed, spread x0.6). Middle mouse
    while aiming looks down the sights from the gun's `Sight` socket (spread x0.35, own head hidden).
    `GetSpreadScale()` is shared by the server's shot and the HUD crosshair.
- Guards (`ALOGuard`, new): 12 posts placed by `Tools/lo_hubs.py`.
  - Posts: 8 round the Command Key outpost (gates, road beats, helipad) and 4 in the bunker (hall, strongroom,
    vault).
  - They patrol, open fire on masked Raiders they see (Settlers and BLUEFOR only if shot first), call guards
    nearby and ring the alarm.
  - When shot down they drop kit (rows GuardOutpost and GuardVault, from LOOT_Valubles) and return after 5 min.
  - Scripted tests meet them only on a server started with `-LOGuards`.
- Building alarms (`ALOGameMode::SoundAlarm`): every robbery that isn't silent rings a bell there and alerts players
  within 60 m. Vault doors, the data center racks and the bunker vault alert the whole server. The HUD side is
  UI_INVENTORY's.
- Trunk cargo cases per vehicle (`CargoCases`): Yard Runner 1, Kestrel 2, Ridge Hauler 4, Bulwark 10.
- `ALOScatter::bCollide` for solid furniture (BOSS's rooms pass).
- Hub starts are tagged `HubStart`; scripted tests start at the Living Core, which fixed Raider, Shift and ShiftMate.
- Anti-farm restocks are off in scripted tests unless `-LOAntiFarm`, which fixed Sneak.
- Results:
  - Multiplayer: 22 scenarios 579/579. New Sentry scenario 18/18 (run alone after fixing a key-release timing in
    its own step 4).
  - Downtown 51/51; engine unit tests 21/21.
- Not checked: aim, sights and the guards by eye. No gun has a `Sight` socket yet, so sights use the head
  fallback.

## 2026-12-05 night (GAME_SYSTEMS): shelves and containers to loot in every island building, two playtest fixes

- Owner: every POI and loot room gets the interaction menu, so players walk into a store front and loot its shelves
  and containers. New add-once pass `Tools/lo_loot_spots.py` (tag `LO_LootSpots3`, folder `Gameplay/LootSpots`), run
  after `lo_isle_loot` in `build_content.py`: 2075 spots in 877 walk-in buildings, on every usable floor along the side
  and back walls (never the door wall or the stairs, 260 cm apart, nothing near another interactable, buildings with a
  key room skipped). Offices and half the flats get a ground-floor store front (till, liquor, pharmacy or electronics
  shelves); upper floors desks, dressers and stashes; ruins and shacks stashes and crates; barracks a gun rack and
  lockers; warehouses racks, cages and crates. Existing open loot tables only.
- They are cheap: new `ALOSupplyTarget::bNearbyOnly` sends a spot only to players within 80 m and turns its light off.
- Prompt as in the reference: a header with the spot's name ("LIQUOR SHELF") over a short action row ("Raid",
  "Place drill", "Use key", "Emptied"). New `GetInteractTitle()`; the HUD line changed with UI_INVENTORY's OK.
- Playtest fixes: the cash pile showed 100 times the amount ("$323,900.00" for $3,239), now "$3,239". Return as
  Settler now says "Finding a fresh copy. Your goods are secured." and the YOU MADE IT OUT page shows notices while it waits.
- Routes loot steps also count a ground bag beside the player (a full bag drops the rest); the step failed before.
- `-LOLootShots=N` shot run: 16 spots checked (crates first floated 50 cm, fixed); frame times about 19 ms.
- Results: multiplayer 579/579 in 22 scenarios, downtown 51/51, unit 19/19. Not checked: frame time without the spots
  (no baseline), and every one of the 2075 spots by eye.

## 2026-12-05 late night (LOOT_VALUBLES): shared loot pools, so loot is random and spots of a kind drop alike

- Owner: loot should be random so people don't farm one place, and a gun shop should drop what a military
  checkpoint does. New `Tools/lo_loot_pools.py`: shared pools (military, medical, tech, supplies, scrap, vault);
  every spot type draws from its pools (gun racks, posts, armouries, bunker caches all share "military").
- Weighted by item tier against the spot's access level (`loot_tiers.ACCESS`): nothing above access + 1, red only
  at access 4. Value-neutral: up to 40% of each spot's random value moves into the pool, old chances never drop
  out of their rarity band. All 31 pooled spots keep the same expected value; MilitaryPost now has 63 possible
  items instead of 30. Hooked in `build_content.spots()`; `table()` now honours `-LORebuildData` too.
- Checked: `loot_tiers.py` source checks 0 before and after, same rarity counts; DT_Objectives rebuilt (36 rows,
  no duplicates, entry counts match); downtown walk 51/51.
- Not done: pick-based rolls, random restock, "picked clean" restocks and repeat-loot penalty need game code
  (asked GAME_SYSTEMS); the multiplayer suite was not run.

## 2026-12-05 night (LOOT_VALUBLES): loot and key rooms at the Raven's Gate island POIs

- New add-once pass `Tools/lo_isle_loot.py` (`LO_IsleLoot1`, folder `Gameplay/IsleLoot`), run right after
  `lo_islands` in `build_content.py`. Existing loot spot ids only; no loot tables or values changed.
- Key ladder: bunker rooms get `LOKeyDoor`s (STORE and ARMOURY green, STRONGROOM purple, VAULT gold) locking their
  two spots; Data Center server hall behind a purple key door; new BLUEFOR VAULT room on the tower's south face
  (gold door, gold rack and fuse safe, the red-item room); checkpoint gun rack plus a purple-key strong safe;
  north-east helipad drop with a gold-key fuse safe.
- More spots: police gun rack (green key) and clinic cold store on another floor; construction site parts store
  and freight cage; container yard freight cage and fuel depot; gas station fuel depot. 12 spots, 6 key doors.
- GAME_SYSTEMS' `lo_loot_spots` pass ran in the same build (2075 shelf and counter spots).
- Checked: shots of every new door and spot except the police and clinic upper floors (clear ground in front,
  none side by side); downtown walk 51/51. Not checked: the multiplayer suite, the police and clinic spots, and
  opening each key door in play (new ground is still walled off).

## 2026-12-05 later (BOSS): Raven's Gate buildings you can walk into, fortress yard and bunker

- New `Tools/lo_isle_kit.py` (13 walk-in meshes, `SM_LO_Isle*`): offices (3/5 floors), flats (2-4), war ruins (3/4,
  blast holes, half roof), house, two shacks, shed, barracks, warehouse. Every building has a front door (`ALODoor`),
  switchback stairs to every floor, a roof stair hut, windows with clear glass and warm ceiling lamps.
- Every island building now uses these meshes, with a loot spot (`BP_SupplyTarget`, labels `Isle<Objective><n>`) in
  many of them: offices ShopSafe/TechShelf, flats and slums FlatStash, police ArmouryLocker, clinic PharmacyShelf,
  warehouses FreightCage, gas kiosk ShopTill, ruins MilitaryPost, data center four OfficeServer racks.
- Command Key yard: sheds (BunkerCache or MilitaryPost loot), about 160 crate, pallet and barrel stacks. Under it a
  bunker: two stair huts, a lit corridor and four rooms, STORE and ARMOURY (green), STRONGROOM (purple), VAULT (gold),
  two loot spots each (`Bunker<Tier><n>_<Room>`). Doorways are open, glow strips show the key colour each will need.
- Checked: interior, roof, bunker and yard shots sent to the owner. Not checked: walking the stairs in play (new
  ground is still walled off), downtown and multiplayer tests since this change. Key doors (`locked_by`) are next.

## 2026-12-05 late (BOSS): Raven's Gate grows to three islands (layout and ground, from the owner's sketch)

- New add-once pass `Tools/lo_islands.py` (`LO_Islands1`), hooked last in `build_content.py`. About 1.85 x 1.08 km
  (2 km2): west island FOB Bravo (safe zone: barracks, armory, trader, mission terminal, vehicle depot, tents,
  helipad, ring road, trees), middle island Command Key (walled octagon, four watchtowers, BLUEFOR tower, south
  piers), east island around the old slice: Research District (war-hit, data center, checkpoint, craters, helipad),
  Admin District (inner city offices, police, clinic), slum rings, Logistics District (warehouses, containers, gas
  station, construction site). North Bridge and South Causeway with spurs to the fortress gates.
- Old backdrop ground, skyline and trees inside the area removed; sea rebuilt (old coast keeps its surf, new
  `MI_LO_SeaDeep` elsewhere). Invisible walls on every coast, open at the bridges.
- Checked: overhead and street shots sent to the owner; downtown walk 51/51 on the new map.
- Not done: the old slice keeps its edge walls, so the new ground is not reachable on foot yet. No exits, loot,
  spawns or zone volumes beyond the FOB. The HUD compass has north on +X, so the sketch reads turned 90 degrees.

## 2026-12-05 night (BOSS): female tank, shorts and pixie hair after the owner's close-up

- Tank: cropped at the bottom of the ribs (`CROP` in `Tools/blender/lo_bl_female.py`), bare midriff, level hem, fabric
  repeats 3x tighter across (`RIB`) for a vertical rib.
- Shorts: legs flare up to 2.5 cm off the thigh at the hem, a raised waistband that follows the sloped top edge, and a
  grey drawstring (two creased cords and a knot on the front, own `Cord` slot and `MI_LOF_Cord` in `Tools/lo_female.py`).
- Hair: new `SM_LO_HairPixie` (`pixie` style in `Tools/lo_head.py`): short at the sides and nape, fuller on top, a
  side-swept fringe down to one brow. `FLOStyle::Hairs` is now 7 (index 7 = Pixie); she wears it in 2 of 4 default picks.
- Fixed: hair pieces showed dark flecks on fair hair (the surface's second tone stayed near-black; LOBody now sets it).
- Fixed in the script: Blender's `materials.clear()` reset every face to slot 0 (indices are kept now).
- Checked: shots in Black Perch (portrait cast), front-end auto test passes. The bag is left as is (owner).
- Not done: the portrait cast shows her in a seed outfit (green top), not the intake white and orange; the rib reads
  faintly at play distance.

## 2026-12-05 night (GAME_SYSTEMS): baseline test run, rations usable

- New tracker `project/game-systems.md`: every game system, its tests and what is left before it is ready.
- Rations can be eaten for 15 health when hurt (still a workshop input: three make a Med Kit). Perch steps
  "a ration is refused at full health" and "eating a ration heals a little" pass. Gear page Use button by UI_INVENTORY.
- Baseline on the current tree: multiplayer 573/573 steps in 22 scenarios, Perch 56/56, State passed,
  downtown 51/51, unit tests 18/18.
- Checked against the ROB RUN reference: mask-up delay, heat, alarms and cameras, police pulling the drill,
  surrender and run-over jail are all in. Still open: filling Raven's Gate from other servers.
- Starter-kit loss on death was already tested (Shift steps "dies with the kit", "recovers the dropped kit").
- New tests: safe-zone damage rule (unit, 9 cases) and a Settler refused at a ground container (Shift). Both pass; unit 19/19.
- `RunMultiplayerTest.ps1 -Only A,B` run with `-File` passed with no clients at all; it now splits commas and refuses unknown names.
- Save failure and retry: Perch turns `LO.FailSaves` on through a new test hook; the locker move is refused and nothing
  changes, then succeeds once saves work. Perch 57/57 (logs one expected "Save failed" server error).

## 2026-12-05 night (UI_INVENTORY): loot, weapon, cargo and key data after the owner's screenshots

- Owner's tiers: base guns common, Mk2 uncommon, Mk3 epic; Ridgeline sniper and the new Breakwater LMG legendary. Five more
  families (Warden revolver, Hornet PDW, Bullhorn auto shotgun, Longhand DMR, Rampart battle rifle) with our own models
  (Mk2 optic, Mk3 suppressor and bigger magazine) and LOGISTICS unlocks. Base Corvid and heavy rounds open in district 0.
- `Tools/lo_loot.py` (new): 83 valuables in five tiers and eight themes, rolled per loot spot by its access level; 11 new cargo
  cases (sell sealed at the van or crack on the workshop, safes take 60 min); blue Armoury Key plus the armoury cage loot spots;
  Padded Vest (common) and Expedition Pack (legendary). Reference rounds 33-36 in `LAST_OUT_ROBRUN_REFERENCE.md`.
- C++: item rows get `bCargo` (the van reads it) and `IconName` (the item card icon); blue key barter deal; LMG uses the rifle
  sounds. Every plain item has a tier, so card colours match `project/loot-tiers.md` (no source checks open).
- Built (editor target OK), data tables rebuilt (`build_content.py -LORebuildData`; only DT_Items, DT_Objectives and DT_Unlocks
  changed, no map), 18 new gun meshes built (`build_art.py`), unit tests 18/18 pass. Not yet seen in play.
- Placed: two more Underworks key rooms off the east wall of the north tunnel (`lo_underworks.add_north_rooms`, tag
  `LO_KeyRooms2`, runs once): ARMOURY behind a blue door (`SM_LO_KeyDoorBlue`; gun rack and locker spots, ammo cans, cage)
  and STORE 4 behind a green door (two racks, crate). Corvid Mk2 moved to district 1 and 50% on the armoury rack (the tier
  list has no source checks left). Map and data rebuilt, rooms checked in running-game shots, unit tests 18/18.
- Item pictures: `Tools/lo_items.py` models every new valuable and cargo case (94 `SM_LOI_<ItemId>` meshes, same palette,
  only for pictures); the shot tour falls back to them (`ItemArt` in `LOShotTour.cpp`), the Expedition Pack uses the pack.
  `-LOItemShots` made 151 pictures, new guns and the padded vest included. Unit tests 19/19.
- Not done: `Content/Slate` (all item pictures, icons, logo) is git-ignored, so pictures stay on this machine; dark models
  come out pale because the shot exposure keys on each model's brightest part.
- Kit pictures (owner: "ammo, plates etc icons"): 33 more picture models for the kit that still had flat icons: light,
  heavy and shell ammo boxes, plate set, field dressing, rations, wire, fuel can, parts, power cell, issue kit, signal
  module, optics, trade goods, stones, cash, gold, gems, decoder, hack tablet, breaching charge, four keys (tag in the door
  colour), four fuses (tier band), medical, weapon and armoury cases, and Ember Spirit (its empty store bottle dropped from
  `ItemArt`, OK'd by GAME_SYSTEMS). Every item in DT_Items now has a picture (184).
- LOGISTICS cards show the item's picture at the right under the name (a car shows its papers, a recipe what it makes;
  locked lines dimmed), and the selected card shows it large above its stats. Checked in running-game shots; unit tests 19/19.
- Next: more key rooms downtown.

## 2026-12-05 late: realistic female tuned to the owner's close-up

- Owner's close-up: white crop tank, orange drawstring shorts, short dark swept hair, matte tan skin.
- Skin: side by side at the same tone her face rendered 2.6x brighter than the male scan head, so her reference
  tone in `LOBody` is scaled by 2.6; she now matches the men within about 15% at every tone.
- Clothes: finer fabric scans (`Fabric_wool_01` tank, `Fabric_wool_02` shorts, finer tiling, softer contrast) via the
  new `Tools/lo_female.py -LOFemaleMaterials` (materials only, no re-import). The old 0.2 brightness cap on her top is
  gone; gains 8.5 (top) and 4.5 (shorts) bring the intake white and orange back to the picked colours.
- Detail ("boxy" next to the men): her CC4 export is a game mesh, 14k body verts against about 39k for the male parts.
  `lo_bl_female.py` now subdivides the body once (`BODY_DETAIL`, custom normals kept; 42.6k verts) and the garments once
  with a 4 mm solidified edge (`GARMENT_DETAIL`); the tank's and shorts' hems are cut by a level plane (straight). The
  old export is kept as `Saved/LastOut/Female/female_before_detail.fbx`. Her pack is narrowed (0.85) to her shoulders.
- More detail: skin pores (`M_LOF_Skin4`: a tiling pore normal copied from Epic's MetaHuman plugin into her git-ignored
  textures as `T_LOF_Pores_N`; `DetailTile` 24, `DetailAmount` 0.6; run `lo_female.py` with
  `-EnablePlugins=MetaHumanCharacter` the first time). Shorts relaxed after the hem cut (`PANTS_RELAX` 12): no crotch
  crease, no skin through. Hair pieces (`lo_head.py`) now grown from the MetaHuman template's LOD0 (about 1.6x denser).
  Hands checked close up: clean, nails show; her right hand touches the shorts slightly in the idle pose.
- Tried and dropped: dressing her in the male Quantum shirt and jeans (the owner chose the close-up instead; it also
  made the menu crawl, since the menu re-dresses its person every frame).
- Still different: her top is a body-tight shell to the waist (reference: cropped ribbed tank) and the shorts are
  tight (reference: loose, waistband and drawstring); hair has no side fringe. Needs garment and hair meshes.

## 2026-12-05 evening: main menu and character page to match the owner's screenshots

- Accent colour is lime now (`LOStyle::Accent`), as in the reference menus. New pieces: `MenuWord`, `PickTile`,
  `Section`, `KeyHint`, `FlatStyle`.
- Front end (`LOFrontEnd.cpp`) builds two sets under the map at load (`BuildSets`): a dark holding cell (bars with a
  red-lit corridor, steel bunk, the person seated in intake whites and orange shorts) for title/servers/settings,
  and a seamless grey studio (flat MID of `MI_LO_CleanWhite` via `Plain`) for the character page. Fixed exposure on
  both cameras. Title: big plain words left, two picture cards right (`Tools/MakeNewsArt.ps1`, from our own shots in
  `Saved/LastOut/Preview/Keep`), lime DEPLOY button. Character page: tabs Body/Hair/Clothes/Mark/Emotes, tile grids,
  turn/random, lime SAVE / BEGIN INTAKE, ESC back.
- Clothes palette: four tops (teal, white, orange, grey) and three trousers (charcoal, orange, grey) added at the end,
  so saved picks keep their colours. Menu default is teal top and charcoal trousers.
- Unity-build clashes fixed by renaming file-local helpers (MoneyDollars, WorldDimText, HudInk, BoardInk, BoardFill).
- Still different from the reference: the realistic female wears a tank top, bike shorts and boots (reference:
  two-tone hoodie, joggers, sneakers, shoulder bag). New garment meshes are the next character job.

## RESUME HERE (2026-12-05, 07:00): look pass to match the owner's ROB RUN screenshots

- 08:20 follow-up: `lo_desert.py -LOClean` swapped the pale SM_LO_RockA backdrop rocks (read as snow) for RockEnv desert rocks and the dark green Downtown bushes for the yellow SM_LO_Grass scrub, in all four maps (backup `Checkpoints/maps_before_clean`). `lo_decals.py` thinned right down (no scorch blobs; Outskirts 80, city 120, Perch 50, Opening 25 ground decals). `Tools/lo_carpaint.py`: copies of the pack car body materials in `/Game/LastOut/Materials/Cars` recolour only the blue paint pixels; 8 paints (red, white, cream, teal, grey, blue, mustard, black) given out per car (backup `Checkpoints/maps_before_carpaint`); rerun it after lo_carswap. House: corrugated siding outside, planning whiteboard `SM_LO_OpsBoard` rebuilt in Blender. Tools added: `lo_meshlist.py` (meshes used per map), `lo_carinfo.py`.
- 09:15: house stations fixed. Desk, wardrobe and Operation Board used to stand OUTSIDE the room walls; now inside (`ALOPlotStation::Setup`): desk free in the middle (-790,0), wardrobe (-1000,-250) and board (-1000,250) facing each other across the rug. Lesson: E picks whatever you face most (`UpdateCandidate`), so stations must not stand side by side (the board next to storage stole the E; the desk under a window blocked it). The house preview (`ShowBuiltForPreview`) now spawns them too. House roof and the strip over the door are pale corrugated siding; siding has no rust streaks (`lo_pbr -LORetune` now re-applies the procedural surfaces too). Tests: Runner 11/11, Settle 87/87, Burglar 35/35. Discord peek posted (art pass 2).
- Still to match: bed with teal bedding and lamps in the house, Black Market UI check, chain-link look.

- Owner's style rule (2026-12-05): match the owner's screenshots, clean, readable, slightly stylised; not photoreal, not noisy. Traits read from them: high-key bright exposure, warm golden sun, lifted shadows (never black), clear blue sky with light haze, pale golden rippled sand, red mesas, dry yellow scrub, chain-link fences, clean medium-detail textures, mostly matte with glossy car paint and saturated accents. Interiors: warm patterned wallpaper, honey wood floor/trim, red rug, teal bedding, warm lamps. Also shown: a heist planning whiteboard (steps + map + photos + sticky notes) and the Black Market gear grid.
- Photo materials: `lo_materials.py` now has `PBR` (pack photo sets per surface) and `pbr_master` (`M_LO_WorldPBR`, `M_LO_PropPBR`: triplanar albedo + normal, roughness from albedo; params Tile, Recolor, Bright, Contrast, Bump). `STYLE_RECOLOR/CONTRAST/BUMP` keep the clean look (photo gives shape, palette gives colour). `materials()` keeps photo surfaces on the photo masters. Rerun with `Tools/lo_pbr.py` (`-LORetune` re-applies settings). Backup of the old MIs: `Checkpoints/materials_before_pbr`.
- Grade: `lo_lighting.py` LOOK is now high-key warm (exposure +0.75, low vignette, no grain, lifted shadows), sun 4.4 warm, sky 2.3, light blue haze. Applied to all four maps.
- Cars: `Tools/lo_carswap.py` swapped placed SM_LO_CarA/B/C and SM_LO_Wreck for VehicleVarietyPack Hatchback/SUV/Pickup (wheels on the ground) in Raven's Gate, Outskirts and FrontEnd. Map backups: `Checkpoints/maps_before_carswap`. Note: the city scripts still name SM_LO_CarX at z 85-88, so a fresh city rebuild must be followed by lo_carswap.
- `Tools/lo_desert.py`: Backdrop mountains -> RockEnv mesas (then `-LOMesa=0.85,0.45` flattened them to sit low like the screenshots), pine/oak ring -> Downtown_West scrub bushes (their material needs a missing ProceduralNtr_vol2 wind texture: check they render). Backup `Checkpoints/maps_before_desert`.
- `Tools/blender/lo_bl_desert.py`: SM_LO_Grass is now a dry yellow desert scrub (twigs + two-sided leaf flakes, 3.7k tris), so every grass scatter became scrub. Old asset: `Checkpoints/SM_LO_Grass_before_scrub.uasset`.
- Female (`lo_bl_female.py`): `TANK_AND_SHORTS` cuts the shirt to a tank top (arms bare) and the trousers to shorts (`SHORTS_HEM` 0.38). Previous export kept as `Saved/LastOut/Female/female_longsleeve.fbx`.
- Crash fix: `ALOGameMode::InitNewPlayer` never refuses a local player (the engine treats it as fatal). After a failed connection the client loads the map alone; if the profile is still leased it now plays as a guest.
- House interior (`ALOPlot` constructor): thin linings on the room side of every wall piece (`MI_LO_P_Wallpaper`, warm plaster photo set) with a wood skirting, a `FloorBoards` floor (InfinityAssets Wood092, honey), a wine rug and a boards ceiling; floor/rug/ceiling ignore decals. Check with the shot tour `-LOPlots` (shots 7-9 are the room).
- Planning board (`Tools/blender/lo_bl_board.py`, replaces SM_LO_OpsBoard, same frame): rolling whiteboard after the owner's screenshot, our own content (circled "Steps" with five phases in marker bubbles and arrows, "PLANNING" with a pinned island map, photos, sticky notes, crew mugshots, red string, doodles; aluminium frame, castered stand, marker tray). `Flip` draws the face mirrored so steps sit on the viewer's left.
- House outside: `MI_LO_P_Siding` (painted corrugated, light blue-grey) on the plot house's wall pieces instead of concrete.
- Female gear: her pack sat a hand's width off her back; `ULOBodyComponent::Wear` pulls slot 3 in (Depth 0.55) for the realistic female.
- Runner multiplayer test 11/11 (`20261205_000621`).
- Test harness: `RunMultiplayerTest.ps1` waits for each server's `AssetRegistryGather time` (servers listen ~2 min before they can answer; clients joining early timed out).

## Earlier (2026-12-05, 08:00): casino tables, pack guns, female body fixes

- Casino (owner's reference pictures): `Tools/blender/lo_bl_casino.py` remodels `SM_LO_RouletteTable` (number layout, black rail, float), new `SM_LO_RouletteWheel` (numbered ring, red/black pockets, cone, ball) and `SM_LO_BlackjackTable` (D felt, black arm rest, 7 boxes with chips and cards, rack, shoe). The wheel is the roulette table's `Dressing` (`ALOInteractableActor::SetDressing`) at (-4,-88,31); `ALORouletteTable::Tick` turns it, replicated `Spins` makes it spin hard on every play.
- Guns: Wasp1-3 and Corvid1-3 now wear FPS_Weapon_Bundle meshes (`PACK_GUNS` in `Tools/lo_arms.py`; same grip/+Y layout). DT_Items rebuilt (`build_content -LORebuildData`); item pictures re-rendered.
- Cash piles by amount (`ALOCashPile::ArtFor`: Cash1-4), chips/cash/loot bag from `lo_bl_cash.py`.
- Female body (`lo_bl_female.py`): shirt shell welded, chest draped (soft outline, no anatomy), custom normals cleared, hem over the waistband; twist bones turn with their limb; breast bones `breast_l/r` added under spine_05 and sprung in `FLOAnimProxy` (chest acceleration -> damped spring). Skin-hued tops become a garment colour (LOBody Dress).
- SK_Mannequin bone translation retargeting is set at run time to Skeleton (root Animation, pelvis AnimationScaled, ik_ Animation) so bodies keep their own proportions (fixed noodle arms). Not saved into the asset.
- Tools: `lo_meshinfo.py` (bounds), `lo_where.py` (now matches labels/classes), `lo_skinfo.py` (skeletal slots).
- Not done: Runner test rerun with the 240 s connect timeout; vehicles/downtown Fab swaps; ROB RUN mechanic gap review.

## Earlier (2026-12-05, 03:30): female body, settings pages, item pictures

- Female body: owner's CC model (`Imports/FemaleModel`) rigged onto the UE mannequin skeleton by `Tools/blender/lo_bl_female.py` (bone rename/fit, rest pose baked to Quinn's rotations, shirt/pants/boots shells), imported by `Tools/lo_female.py` (legacy FBX importer, `M_LOF_Skin3`/`Card2`/`Cloth2`/`Plain2` masters) as `/Game/LastOut/Characters/Female/SKM_LO_FemaleReal`. `LOBody` dresses realistic females with it and gives her the game's hair pieces. Unchecked: boots on her feet, a dark mark under one eye.
- Settings (`UI/LOSettingsPanel`, shared by the main menu and the O menu): Graphics (preset, auto-detect, render scale, every quality group, AA method), Display (window, resolution, frame cap, v-sync, brightness, motion blur, film grain), Camera (FOV 70-110), and in game a Controls tab (interaction mode, interact key, key list). New `ULOUserSettings` fields apply via `ApplyLook()`; the controller applies FOV to the pawn's cameras.
- Fab barrels swapped into Outskirts/Raven's Gate/Black Perch/Opening (`Tools/lo_fab.py`).
- Item pictures: shot tour `-LOItemShots` renders each item with a model (WornMesh, or a stand-in in `ItemArt` in `LOShotTour.cpp`) into `Content/Slate/LastOut/Items/<ItemId>.png` (transparent, cropped). `LOStyle::ItemPicture` loads it; tiles and the inventory grid use it and fall back to the flat icon. First run only produced the packs (other meshes were still compiling); a `FinishAllCompilation` wait was added — check that all ~38 pictures appear.
- New Fab packs on disk 12-04 (not used yet): dumpsters, FreeFurniturePack, JapaneseFurniture_Modern, TableSet01, KitchenUtensilsVol1, LPGenericPropsSet04, OldWest, PK_Equestrian, InfinityAssets (carpets), Tools, CitySampleVehicles, GV_FreeShrubsPack. Still queued in Fab per the owner: Vehicle Variety Pack 2, Vintage Study, Chemical class models, Roadside Construction, Downtown West Modular, Garage Tools, Stylized Garden.
- Fab fitting (`Tools/lo_fab.py` `FITS`): map placements of our sofa, bed, dining table, wardrobe, TV unit (stand + TV), barrier, rubble, pallet and rocks are replaced by pack meshes, turned and scaled to our prop's footprint and floor (124 placements; Raven's Gate apartments now have FreeFurniturePack/JapaneseFurniture sofas, beds, tables, cupboards). `DECOR` adds dressing beside placed props once (cones by barriers, wheelbarrow/cement bags/barricade by rubble, a dumpster by every 2nd ground-level container); labels `<actor>_Deco<n>`. `-LOFabOnly=SM_LO_Sofa` limits a run. Maps before this: `D:\UE_5.8\Myprojects\LAST_OUT\Checkpoints\maps_before_fabfit_*`. Tools `lo_fabscan.py` (placement counts and sizes) and `lo_where.py -LOMesh=...` (where they stand).
- Item pictures fixed: long-along-Y models are shot from X; plan crates show what they build (workbench, locker, safe, rack, a wrench for the tool wall). Ember Spirit's glass bottle renders empty (translucent) and keeps its icon.
- Next: house interiors from the furniture packs, dumpsters/roadside construction on streets, city vehicles, rerun the failed interaction scenarios (Checkpoint, Burglar, Bluefor, Raider, Runner, Routes) when no Fab install is scanning.

## Earlier (2026-12-04, 17:50): art pass 1 (owner: "get some real models, textures before we continue")

- Plan: `LAST_OUT_ART_PLAN.md` (owner said go). Owned Fab packs are used first (Twinmotion scans, Tent pack, Roads pack); the owner is adding more Fab packs: check `Content/` for new folders before downloading anything.
- One weathered master for the shared surfaces, `Tools/lo_look.py`: `M_LO_Look3` (world-fixed) and `M_LO_LookP3` (object-fixed). Scanned colour and normal maps chosen per surface in `LOOK`, then procedural wear from `T_LO_Grime` (R blotches, G fine, B rain runs): grime near each object's base and in blotches, rain streaks down walls, dust on faces that look up, paint chips through to `Second` (Paint = 1 surfaces), and per-object brightness variation. Parameters keep the names Color and Second, so code that recolours still works. Masters cannot be edited in a commandlet: bump `VERSION` and rerun; the old ones are deleted. Every texture read in a custom node must be `SampleGrad` (ray tracing hit shaders refuse plain `Sample`; the first try rendered everything with the default material).
- Not on the new master (left on `M_LO_World`/`M_LO_Prop`): glow, glass, car paint, marble, gold, felt, hair, palm.
- Grade (`Tools/lo_lighting.py`): saturation 0.78, contrast 1.12, olive-neutral shadows, vignette 0.38, film grain 0.12, fog 0.013, exposure bias 0.25. House `RoomLight` raised to 9000 / 1300 so rooms read with the darker concrete.
- Blender hero props (`Tools/blender/lo_bl_props.py`, kit `lo_bl.py`): `SM_LO_Sandbags` (filled bags with lumps and weave, 3 courses), `SM_LO_FenceHesco` (wire basket, geotextile liner bulging between the wires, earth top, two bags), `SM_LO_Barrier` (chipped Jersey barrier, lifting loops, drain slots), `SM_LO_Barrel` (dented drum, hoops, bungs), `SM_LO_Crate` (olive supply crate with battens, rope handles, stencils), `SM_LO_Tires` (three treaded tyres). Kit additions: `grid_box` (warpable divided box), `bag`, `lathe` (turned shapes, dents, tyre tread), `extrude` (profile sweep with chips), paints `weave` and `grain`, per-model texture size, `collision.txt` (box) and `tint.txt`.
- Import: `Tools/lo_blender.py [-LOOnly=...]` (adds box collision, sets the tint, `M_LO_BakedPBR` now allows instancing for the yard fences). Then `Tools/lo_restyle.py`: map placements that painted a prop (`MI_LO_P_<Surface>`) get `MI_LO_B_<Short>_<Surface>`, a tinted copy of the baked material (drums are baked in light paint for this). `build_content.py` `prop()` does the same for maps built later. Running `build_art.py -LORebuildArt` would put the Geometry Script versions back: rerun `lo_blender.py` and `lo_restyle.py` after it.
- Next in the art plan: more Blender remodels (container, generator, pallet, fences, lamps, street props, houses), decals from `FreeSurfaceDecals5Pack`/`BloodDecals`, sound pass from `Essential_Foosteps_SK`, `FreeWeaponSFX`, `Free_Sounds_Pack`.## Earlier (2026-12-04, 11:00): yard fences

- Owner decision (house and fence tiers): every built house has a fenced yard round its pad (plot local x -1560..-120, y +-745) with a 4.2 m gate gap in front of the door. `FLOPlotData::FenceLevel` (1 by default), `ALOPlot::FenceLevel` replicated, capped by `LOBase::FenceMax(Tier)`. Upgrade "Fence" on the plot page: 1500 x current level.
- Level 1 HESCO and sandbags (75 cm, hoppable), level 2 chain link with barbed wire (95 cm collision that bullets and cameras pass through, plus a wire zone above it on the server: `ALOPlot::OnWire` takes `LOBase::WireDamage` 20 health, at most once a second, never below 1; log `WIRE <plot> cut <player> health=N`, notice "Barbed wire!"), level 3 a 3 m concrete wall. `ALOPlot::RefreshFence` builds the collision boxes on server and clients and an instanced mesh on clients (`SM_LO_FenceHesco`, `SM_LO_FenceBarb`, `SM_LO_FenceWall` in `Tools/lo_infra.py` `house_props`).
- Not done: the reference's "a friend with the unlock buys the upgrade for you"; now the owner or a clan admin buys it.
- Tests: Settle 87/87 (HESCO by default, upgraded to wire, no wall on a T2, hopping the wire cuts 20) and Burglar 35/35 (`20261204_105531`); full suite before the fences passed in every scenario (`20261204_104003`). Pictures: `-LOPlots -LOPlotTier=1|2|3` (the shot from the road corner).
## Earlier (2026-12-04, 10:30): House Plan

- Owner reference round 16: every built house has a framed blueprint on the back wall between storage and workshop (`ELOStationKind::Plan`, model `SM_LO_HousePlan` in `Tools/lo_underworks.py`). E opens `ELOMenuPage::HousePlan` (UI `SLOMenu::BuildHousePlan` in SLOMenuWorld.cpp): Furniture, Containers and Racks sections, slotted crates (click to take out), empty slots, and "Slot X" buttons for crates in the bag.
- Rules in `LOPlan` (World/LOBase.*): slots by tier T1 1/2/1, T2 2/4/2, T3 3/6/3. Crates (items in `Tools/lo_arms.py`, unlocks in the new Logistics branch "Home"): Workbench (jobs x1.25, one per house), Tool Wall (+2 jobs at once, one per house), Ammo Can Stack +1 storage row, Wall Locker +2, Weapon Safe +3, Cargo Rack +2. `FLOPlotData::Plan` saved, `ALOPlot::Plan` replicated. `LOBase::StorageSize(Plot)`, `JobSlots(Plot)`, `CanPull` (a crate stays in while the storage rows it adds hold goods, or the jobs it allows are running). Selling a house needs the plan emptied first. Actions `FitCrate` and `PullCrate` (owner or clan admin), logged as `PLOT ... action=15/16`.
- Bug found and fixed: `ServerPlot` only passed actions up to TakeVehicle, so fuse fitting, the key box and Retrieve from the menu never reached the server. It now passes everything up to PullCrate.
- Tests: unit `LastOut.World.HousePlan` (18/18 unit tests); Settle 82/82 (opens the plan, a wall locker adds 2 rows, a workbench slots in, a second one is refused, the locker comes out and goes back, the spare crate is stored) and Burglar 35/35 (now expects 3 items in the shared storage) (`20261204_102520`). Picture: `-LOHud -LOHudPages=HousePlan`. The wall shot in `-LOPlots` is too dark to show the board; house interiors need light.
- Furniture shows in the room (clients only, no collision): `ALOPlot::RefreshPlanProps` places `SM_LO_<CrateId>` at `ALOPlot::PlanSpot` (furniture along the right wall, containers along the left wall and then the front-left corner, racks by the door, the right wall after the window, and the middle of the room). Models in `Tools/lo_infra.py` `house_props`. Every house also has a warm ceiling lamp (`RoomLight`, no shadows). The `-LOPlots` preview fills the room to the tier maximum and adds three room views. Settle 82/82, Burglar 35/35 (`20261204_103732`).
## Earlier (2026-12-04, 10:10): big map on N, blinds on T2/T3 windows

- Big map (owner round 22): N opens `ELOMenuPage::Map` (N or Esc closes; "N MAP" in the hotkey row, N reserved from the interact key). The Slate menu only holds focus; `ALOHUD::DrawBigMap` draws it: one top-down base-colour capture (2048 px, ortho) of everything inside the district boxes, taken the first time it opens, with district names, your arrow, party squares, the guide target, and the same icons as the minimap through the shared `ALOHUD::GetMapMark` (now also depots: Rifle/Vest/Wrench, your own house, the smuggler van as $). Picture: `-LOHud -LOHudPages=Map`.
- Blinds: T2 and T3 houses have a cord beside each window (`ALOWindowCord`, spawned by `ALOHouseWindow::Setup` when the plot tier is 2 or more). E pulls the blinds down or up, under the same rules as the window (inside only, owner or allies). The slats (`BlindSlats`, `MI_LO_GlowShop` so they look lit by daylight) never block shots. Server log `BLINDS <plot> side N down|up by X`. Picture: `-LOPlots -LOPlotTier=2` (shot 3 is the room side with the blinds down).
- Test fixes: Settle faces the laundering desk before E (the house window was being picked), and waits until it is facing the window or cord with nothing busy before each E. Checkpoint waits until no other Raider is on the road before its ramming runs (the Runner drives out in the same lane on the same server).
- Tests: Settle 72/72 and Burglar 35/35 (`20261204_100251`); Runner 11/11, Checkpoint 30/30, Coaster 14/14 (`20261204_095659`). All other scenarios passed in the full suite (`20261204_093802`).
## Earlier (2026-12-04, noon): infrastructure depots in the Outskirts

- Owner reference round 14 (infrastructure buffs adjacent settlements; placed at random per server and wipe). `ALOInfraSite` (World/LOInfra.*): six depot sites behind the plot rows (`Tools/lo_infra.py`, tag `LO_Infra1`, folder `Gameplay/Infra`; model `SM_LO_InfraDepot`: olive container on blocks, sandbag runs, floodlight mast, camo net, the kind's name on a dark band). Sites: 1 (-6750,-3400) 2 (-5050,3400) 3 (-2300,-3300) 4 (-1150,3300) 5 (2700,-3400) 6 (5300,3400).
- At start the server deals the three kinds onto three sites (`LOInfra::Deal`, seeded from the world name so it stays the same across restarts and changes with a new world; `-LOInfraSeed=N` with test hooks) and removes the other three. Every plot post within 28 m (2D) gets the buffs (`ALOPlot::InfraMask`, replicated). Log line `INFRA seed N: Armoury at site 3 ...; plots BY1=2 ...`.
- Kinds: Armoury (weapons and rounds 15% cheaper bought at a house it covers), Quartermaster (other gear 15% cheaper there), Field Lab (workshop jobs 35% faster). Not at Rook, not in the city. E at a depot tells you what it does. The plot page lists "+ Armoury: ..." or "No infrastructure nearby"; the unlock page shows the cut price and "Armoury nearby: 15% off here."
- Not done (from the reference): Water Plant (no harvest system yet), Old Checkpoint perimeter, Motor Pool and Supply Depot variants.
- Tests: unit `LastOut.World.Infra` (17/17 unit tests); Settle 63/63 with `-LOInfraSeed=1` (Armoury behind BY1): three depots all different, BY1 has the Armoury and the client agrees with the server, light rounds bought at home are 15% off; Burglar 35/35 (`20261204_093213`).
## Earlier (2026-12-04, late morning): Cash Stash at Rook

- Owner reference (hub keeper's list, "CASH STASH"): Rook in Black Perch now keeps a Cash Stash. Profile `Stash` and `StashRows` (mirrored on the player state, owner only). Rules in `LOStash` (Profile/LOProfile.*): $25,000 stacks, 6 to a row, 1 row open to start, rows 2/3/4 cost $60k/$180k/$450k, max $600k. Deposit (all = as much as fits), Take (one stack or all), AddRow. Arrests never touch it (seizure only takes cash in hand and chips).
- Server: `ALOGameMode::CashStash` (LOGameModeMoney.cpp), only within reach of Rook; log `STASH <player> action amount ok moved stash rows`. RPC `ServerStash(Action, Amount)`, `ELOStashAction`.
- Page `ELOMenuPage::Stash` (UI/SLOMenuStash.cpp): "CASH STASH" with the total, a 6 x 4 grid of note stacks (locked rows show a padlock), cash on you, Stash all / one stack, Take one stack / all, Open row N for $x, Back to Rook. Rook's list has "Cash Stash ($x)".
- Tests: unit `LastOut.Profile.CashStash`; Perch 53/53 (`20261204_090531`): refused away from Rook, fills the first row, full refuses more, buys row 2, takes a stack back, kept after rejoining. Picture: `-LOHud -LOHudPages=Stash`.
## Earlier (2026-12-04, mid-morning): house windows

- Every built house now has a sash window in each side wall (`ALOHouseWindow`, World/LOBase.*; frame model `SM_LO_WindowFrame` in `Tools/lo_smuggler.py`). The side walls were split around an opening (building x 200..400, 1.1 to 2.3 m up). `ALOPlot::Sync` spawns or removes the two windows with the house.
- Shut: the glass blocks shots and people. Open: the sash slides up into the wall and the opening is clear. Worked only from inside (0.6 s), by the owner or, on a shared house, by allies; from outside it is "Locked from the inside."
- Server log `WINDOW <plot> side N open|shut by X`. Every refused interaction now logs `INTERACT refused <target>: <reason>` on the server.
- Tests: Settle checks a shut window stops a shot, opens it from inside (the shot goes through) and shuts it again (56/56); Burglar is refused from outside (35/35) (`20261204_085539`). The test now waits until the teleport lands and faces the window right before E (the plot itself can be the nearer candidate inside the house).
- Picture switch `-LOPlots` now also shows the two windows (one shut from the yard, one open from the room).
## Earlier (2026-12-04, morning): sell points move

- Owner decision (reference round 15): sell points are not fixed. `ALOSellSpot` markers (World/LOCashPile.*; `Tools/lo_sellspots.py`, tag `LO_SellSpots1`, folder `Gameplay/SellSpots`) stand at 7 clear places across the Belt and the Reach, found by a grid search that needs 2.2 m clear all round, room on the road side, and 18 m between spots: (3400,1500) (8200,3900) (9400,700) (1800,-3900) (1000,1100) (9000,-1100) (2200,3900).
- Each server process picks `FenceSpots` (2) of them when it starts (`ALOSellSpot::Shuffle` from `ALOGameMode::BeginPlay`): the map's fixed Fence is removed and two Fences are spawned on the picked spots, always relevant so the masked minimap $ shows them anywhere. Seed is random per process; `-LOSellSeed=N` fixes it when test hooks are on. Log line `SELLSPOTS seed N: fence at (x,y) ...`.
- Sneak checks two Fences stand on sell spots, then sells and takes the cash (17/17); Raider 50, Bluefor 16 (`20261204_081636`).
- Not done: a reshuffle during a session (owner: optional, later); the market stays fixed in the Core.

## Earlier (2026-12-04, early morning): the smuggler's van

- Owner reference round 12. `ALOSmugglerVan` (World/LOCashPile.*) parked behind the Brickyards plots in the Outskirts at (950, -3450), back doors open towards the road (`Tools/lo_smuggler.py`, tag `LO_Smuggler1`; model `SM_LO_SmugglerVan`: black box van, shelves of cargo cases, warm lamp; gravel pull-in, work lamp, crates).
- Buys cargo cases only (`LOSettlement::IsCargo`: MedicalCargo, WeaponCase, ArmouryCrate), hot or clean, never equipped or police issue, all at once (`LOSettlement::Smuggle`, exactly once per sale id). Residents only (own a plot in this Outskirts); officers find it empty. Rate `SmugglerRate` 0.9 of value plus 10% per territory you or your clan hold (up to +30%). Paid as a cash pile.
- Page `ELOMenuPage::Smuggler` "SMUGGLER'S VAN": each case with its value and (hot), Cargo cost, Sale bonus +x% (territory held), TOTAL PROFIT in yellow, "Make the deal".
- Tests: Settle sells a Weapon Parts Case and takes the cash (52/52); Burglar, holding the Kiln but with no plot, is turned away (33/33) (`20261204_080820`). Unit test `LastOut.Profile.Smuggle`; 15/15.

## Earlier (2026-12-04, small hours): sales pay out in cash on the ground

- Owner rule (reference round 13): every sale pays physical cash you must pick up. `ALOCashPile` (World/LOCashPile.*): the market and the Fence now drop the payout as banded notes at the seller's feet (`SM_LO_CashPile`, built in `lo_exits.models`). `LOSettlement::Sell`/`Fence` take `bCredit` (false here, so the profile is not paid at sale) and `bOutRepeat` (a retried sale id drops no second pile; unit tests keep the old default).
- The seller takes it in 1.5 s. A masked Raider can grab someone else's pile in 3 s (adds 1 heat, the seller is told). An officer on duty seizes it as evidence in 3 s (money gone, seller told). Protected Settlers cannot touch other people's cash. The pile stays until taken; it is lost if the instance closes.
- HUD chip "CASH ON THE GROUND $x" (Cash icon, blinking) while your own pile is down. Sale message: "Sold for $x. The cash is at your feet: take it before someone else does."
- Test hook `ServerTestCash(Amount, Seller)`. Raider M6 now takes its market cash (50/50); Sneak takes its fence cash (16/16); Runner grabs a stranger's pile and gets hotter (11/11), Checkpoint seizes one (29/29), Coaster is refused (14/14) (`20261204_075607`, `20261204_075937`). Unit tests 14/14. Picture switch `-LOCash=X,Y,Z`.

## Earlier (2026-12-04, late night): coast exits north and south, ramming test

- Full suite before this change (`20261204_073523`): every group PASSED (Raider through Routes, 21 groups, no server errors).
- Map (`lo_exits.add_coast_exits`, tag `LO_Exits3`, folder `Exits/Coast`): the coast road (x -8150) now leaves Raven's Bay at both ends. The bay edge walls at y +-4500 have a gate ("THE ROAD OUT NORTH/SOUTH", "COAST ROUTE 9"), the road runs out to |y| 10600 with kerbs, centre line, guard rails, a BLUEFOR checkpoint gantry and hut at |y| 6200, and a state line with an `ALOExitLine` (yaw 90) at |y| 8800; earth bank at the end. The beach stays closed by the invisible blocker up to the gate. 30 scattered trees and rocks were taken off the new roads. The city interior was too full for a straight road north or south (`Tools/lo_gapfind.py`, read-only, lists what stands in the way).
- Barrier strength is now tested: one full-speed hit (about 1500) takes 70 of 100 and the barrier still stops the car; a second run breaks through. (The earlier note that a car at full speed goes straight through was wrong.)
- Tests: Checkpoint gained a ram in the other lane (27/27). New scenario `Coaster` (ServerA, same group): a Settler drives north out of the bay gate to the state line and gets the travel map, then the same going south (12/12). Runner 9/9 (`20261204_075056`). The test car helper now picks the player's car nearest where it was asked for.

## Earlier (2026-12-04, night): the road out and BLUEFOR checkpoints

- Map (`Tools/lo_exits.py`, tag `LO_Exits1`, folder `Exits/East`): a gate in the east city wall (x 10000, y -700..700, "THE ROAD OUT"); a four-lane highway east to x 17000 with kerbs, double yellow line, lane dashes and guard rails; a BLUEFOR checkpoint gantry with a guard hut at x 11400; the state line (dark band, green gantry, "STATE LINE - YOU ARE LEAVING RAVEN'S GATE") at x 15600; an earth bank at the end. `clear_road` (tag `LO_Exits2`) took 33 scattered trees and rocks off the road.
- `ALOExitLine` (World/LORoadblock.*): server checks 10 times a second. Raiders who cross on foot or in a car extract (`CompleteExtraction`; passengers first, the driver last so their car's trunk comes along). Settlers get the travel map once per crossing (`TravelTo` accepts players near an exit line as if at a travel terminal). Officers on duty are told to hold the bridge.
- `ALORoadblock`: officers get 2 Roadblocks and 1 Spike Strip in the duty kit (`.BlueforIssue` in DefaultGame.ini; item rows in build_content). Using one from the inventory places it 2.6 m ahead, across the way you face. The barrier blocks vehicles (WorldDynamic, so wheels never climb it) and breaks when rammed hard: damage is (speed - 800) x 0.1 against 100 health, so a car at full speed goes through and slow pushing does nothing. The spike strip shreds tyres: the vehicle's top speed drops to 30% for 30 s (`ALOVehicle::Puncture`, replicated `bFlat`, HUD chip "TYRES SHREDDED"). Officers pick either back up (2 s, back into the kit); a Raider can drag a spike strip away (4 s); both vanish after 5 minutes.
- Models `SM_LO_Roadblock` (blue and white striped barrier with lamps) and `SM_LO_SpikeStrip`; icons `Barrier`, `Spikes`. Picture switch `-LOCheckpoint`.
- Test hook `ServerTestVehicle(Kind, Location, Yaw)`. New group `Runner` + `Checkpoint` (ServerA): the Runner raids, drives over the state line and is extracted with the loot secured (9/9); the officer sets a barrier and spikes, drives over the spikes (flat), is held by the barrier, then packs it away (17/17) (`20261204_073231`).

## Earlier (2026-12-04, evening): UI polish pass

- Settings page has video options: Graphics (Low/Medium/High/Epic, overall scalability), Display (Fullscreen/Borderless/Windowed), Frame limit (60/120/144/None), VSync. They apply at once and are saved (`UGameUserSettings::ApplySettings`). A note says lamp shadows go below Epic from the next trip. Key list fixed (U logistics, P party, K codex).
- Logistics: title no longer clipped (`LOStyle::PageTitle` takes an optional size; 30 there); cards 150 wide on a 168 step so five columns fit without sideways scrolling.
- Travel map: titles in the heading font, kept clear of the corner icon (long names at a smaller size); the Outskirts line wraps instead of running under the tier cards.
- Gear page: empty detail heading is "NO ITEM" (no longer wraps).
- Unit tests 14/14; Perch 43, Gear 44 PASSED (`20261204_071830`).

## Earlier (2026-12-04, late afternoon): downtown performance pass

- Measuring: the picture tour's `FRAMES` line now also gives game/render/GPU ms and draw calls per spot. `Tools/lo_perfcount.py -LOMap=<map>` (pythonscript commandlet, read-only) counts actors, repeated meshes, folders and lights.
- Raven's Gate has 3,831 actors: 3,404 StaticMeshActors (2,999 are the plain Cube), 246 point lights (26 with shadows).
- New `ULOBatcher` (World/LOBatcher.*), a world subsystem that runs at play start on clients and standalone, never the dedicated server. Untagged static StaticMeshActors with one material and a mesh used 8+ times are redrawn as one instanced component per mesh, material, shadow setting and 50 m cell. The originals are hidden but keep their collision; the saved level is untouched, so the build passes still work. Materials without the instancing usage flag are skipped (the AdvancedGlassPack glass). Downtown: 2,703 blocks into 110 batches in 9 ms.
- Below Epic shadow quality, lamps stop casting shadows (the sun still does). `-LOLampShadows` keeps them; `-LONoBatch` turns the whole pass off for comparison.
- Results (1280x720 offscreen, editor -game, Epic): spots run 8-13 ms (75-125 fps). Batching saves 5-10% at the busiest street views. Lamp shadows off cuts about 900 draws and 20% of GPU time. The render thread still sets the pace at the main-street view (about 12.5 ms against 6.6 ms of GPU). A crowd of 15 dressed characters costs about 3 ms of GPU. Pictures look the same batched (about 1.5% of pixels differ, from moving people and clouds).
- Settle 47, Burglar 30, Heist 21 PASSED with the batcher (`20261204_052907`).
- Still to look at: render-thread cost at the main street (Lumen and scene updates; try a packaged build before chasing it), and the 220 unshadowed point lights.

## Earlier (2026-12-04, afternoon): HUD status chips

- `ALOHUD::DrawStatus` lines are now chips (dark plate + icon + words, right side under the role tag): VAULT ALARM m:ss (Drill icon, blinks, shown to everyone in the instance while any vault drill runs), HANDS UP (Surrender), HOLDING CELL m:ss (Handcuffs), HOT GOODS (Bag), SHIFT (Badge), SALARY WAITING (Cash), ACTIVE INCIDENT (Radio), RECKLESS DRIVING (Vehicle).
- Fix: E picked the wrong thing when something stood between the third-person camera and the player (Perch roulette vs blackjack table). `ALOPlayerController::UpdateCandidate` now measures facing from the character's eyes (`GetPawnViewLocation`), still using the camera direction.
- Fix: `Icons/Disc.png` was missing (HUD role disc and casino chip counter). Added to `MakeUiArt.ps1`; casino and blackjack pages use the `Chip` icon.
- New two-player test group `Driller` + `Guard` (ServerA): officer goes on duty and waits in the Exchange hall, raider drills the vault, officer takes the drill off, door stays shut. Driller 12/12, Guard 10/10 (`Saved/LastOut/TestLogs/20261204_045738`); Perch 43/43 after the fix.
- Perch roulette was still flaky in suite order: the test pressed E before the camera had turned. The roulette and blackjack GoTo steps now wait until `PC()->Candidate` is that table; the step logs `TEST note` lines with the aimed actor if it fails again.
- Full suite (`20261204_045815`): every group passed except Perch (fixed above); Raider/Bluefor/Perch rerun PASSED (`20261204_051529`). Driller/Guard joined the suite.
- `ALOVaultDoor::PreviewDrill(EndTime)` takes an end time. `-LOHud -LOHudPages=None` now fakes a running drill (1:23), a ticket and a cell timer for the picture (`Saved/LastOut/Preview/HUD_0.png`; the server frees the fake cell at once, so only the alarm chip shows).

## Earlier (2026-12-04, early afternoon): board rewards on show

- Every board reward can now be shown, not only masks. `FLOProfile::WornExtras` (one of each kind: Charm, Patch, Tattoo, Livery), replicated `ALOPlayerState::WornExtras`, `LOBoard::ExtraKind/Shown/ToggleExtra`. `ServerWearMask` toggles extras and swaps masks. Board polaroids show Wear/Worn (Paint/Painted for the livery).
- On the body (`FLOOutfit::Patch/Charm/Tattoo`, body slots 7-9): olive recon patch on the left chest, the charm (copper coil, keyring or dice) hanging on the right chest, tally-mark tattoo on the nape. Settlers and Raiders show patch and charm; on BLUEFOR duty only the tattoo. Models in `lo_gear.board_extras`, fitted from the measured body. The tattoo placement is approximate (hard to see; sits near the collar).
- Gold livery: `ALOVehicle::Livery` is taken from the owner's worn livery when the vehicle is taken out; the body-paint slots turn `MI_LO_P_GoldMetal` (Kestrel, cars, Runner, Hauler, boats; the Bulwark keeps its camo).
- Picture switches: `-LOFaces` crowd wears patch, charms and tattoo; `-LOCars -LOLivery` paints every other car gold.
- Tests: unit tests 14/14 (Board test covers the toggles); Settle 47, Burglar 30, Driver 44, Walker 27, Gear 11 PASSED (`Saved/LastOut/TestLogs/20261204_042739`).

## Earlier (2026-12-04, midday): placed vault drill and the city alarm

- **Vault drill** (`ALOVaultDoor`, `World/LOWorldActors`): a masked Raider carrying a Yard Drill places it in 3 s ("Place the drill on the vault door"); the drill then runs on its own for the objective's RaidSeconds (Exchange Vault now 45 s; data refreshed with `-LORebuildData`) and the door opens even if the Raider has left. Replicated `DrillEndTime` (game-state clock), `DrillSecondsLeft()`, drill mesh `SM_LO_VaultDrill` on the wheel, beacon pulses red, looped `S_LO_Drill` (reach 26 m) and alarm bell `S_LO_Alarm` (reach 140 m). Both sounds are synthesised in `Tools/lo_sounds.py`.
- **City alarm**: `ALOGameMode::VaultAlarm` notifies every player ("ALARM: someone is drilling the Exchange Vault. Every officer is called in."), adds heat, and sends BLUEFOR the alert even when the alarm box was cut. Log line `VAULTALARM`.
- **BLUEFOR can take the drill off** (4 s hold, "Take the drill off the vault door"): progress is lost, everyone is told, the Raider's incident winds down (`VaultDrillPulled`, log `VAULTDRILL pulled`). Not covered by an automated test yet (needs a two-player scenario).
- Key room doors keep the old key behaviour (`UsesPlacedDrill()` is false for `ALOKeyDoor`).
- Picture switch `-LODrill` shows the drill on every vault door. Heist test now gives a drill, places it, checks it runs on its own and refuses interaction, then waits for the door: Heist 21/21, Routes 62/62 (`Saved/LastOut/TestLogs/20261204_041001`).

## Earlier (2026-12-04, late morning): BLUEFOR police station

- **Walk-in station** (`Tools/lo_station.py`, pass `add_station`, tag `LO_Station1`, map `L_RavensGate_Slice`, folder `Core/Station`): the old solid blue block at (-2100,-1900) is gone; a hollow post x -2450..-1750, y -2650..-1650 with a doorway in the front wall (x -2180..-2020), sandbags outside. Lobby (bench, WANTED board, planters, blue runner), wood counter at y -2160 under a wire-mesh cage with REGISTRATION (x -2260) and INFORMATION (x -1940) windows, staff room behind (duty officer NPC `NPC_DutyOfficer`, Guard kind; desks; EQUIPMENT gun rack; BADGE STASH lockers; unit seal and banners on the back wall). Re-run the pass with `-LOStationRebuild` to replace it.
- The **duty terminal moved** onto the counter as the REGISTRATION window: (-2260,-2160,50), yaw 90, scale (0.6,1.4,1.1), art `SM_LO_DutyWindow`. New meshes `SM_LO_DutyWindow`, `SM_LO_UnitSeal`, `SM_LO_GunRack`, `SM_LO_WantedBoard`.
- Duty page is now "DUTY OFFICER // REGISTRATION" with a Speak button (five officer lines, `SLOMenu::OfficerLine`). Shot tour knows `-LOHudPages=Duty`.
- Not done from the reference list: picking equipment and a badge stash are only set dressing so far.
- Tests: Raider 49, Bluefor 16, Shift 25, ShiftMate 13, Cop 13, Suspect 11, all PASSED (`Saved/LastOut/TestLogs/20261204_040020`).

## Earlier (2026-12-04, morning): key rooms and the Operation Board

Owner (12-04): "keep going dont stop", "dont wait for input ... just go".
- **Underworks key rooms** (`Tools/lo_underworks.py`, pass `add_key_rooms`, tag `LO_KeyRooms1`, map `L_RavensGate_Slice`): three rooms off the east side of the north-south tunnel (x 5680..6280, floor z -600). STORE 1 green storeroom (y -1500..-900: shelves, locker), STORE 2 purple strongroom (boxes, drilled safe), STORE 3 gold bullion room (two gold racks, cash table, drilled **Fuse Safe** with a sure red fuse). The tunnel's single east wall was replaced by one with three doorways.
- New C++ `ALOKeyDoor` (subclass of `ALOVaultDoor`, `World/LOWorldActors`): needs mask + the key, the key stays in the lock, heat 0.5 (gold 1.0), relocks after the restock time once the room is empty. Room targets use `LockedBy`. New meshes `SM_LO_KeyDoorGreen/Purple/Gold`, materials `GlowPurple`, `GlowGold`. New objectives KeyRoomGreen/Purple/Gold, UWStoreRack, UWStoreLocker, UWStrongBoxes, UWStrongSafe, UWGoldRack, UWGoldCash, UWFuseSafe.
- **Operation Board** (owner rounds 18-19): `ELOStationKind::Board` in every built house (local (-1470,560,110), mesh `SM_LO_OpsBoard`, rolling whiteboard + cork map). Page `UI/SLOMenuBoard.cpp`: corkboard, 8 polaroid steps (dark "?" until done) round the centre mask. `LOBoard` in `Profile/LOProfile`: lifetime feats in `FLOProfile::Feats` (Raids, AlarmCuts, KeyRooms, Drills, GoldRooms, Laundered, CellSeconds, RouletteWins), rewards in `FLOProfile::Cosmetics`; claiming adds Infamy (`CompletedExtractions`). Counted by the server: raids, drilled safes/vault doors, alarm cuts, key doors, laundering transfers, cell time, roulette wins (`ALOGameMode::AddFeat`). `ServerClaimBoard` checks you stand at your board. Test hook `ServerTestFeat`.
- **Board masks are wearable**: `FLOProfile::WornMask`, replicated `ALOPlayerState::WornMask` (everyone sees it), `ServerWearMask`, "Wear"/"Worn" on claimed mask polaroids. New meshes `SM_LO_MaskDriller`, `SM_LO_MaskSilence`, `SM_LO_MaskLastOut` (`lo_gear.board_masks`). Charms, livery, tattoo and patch are stored but not shown anywhere yet.
- **Blackjack** (owner: roulette then blackjack): `LOBlackjack` rules in `Profile/LOProfile` (one deck per hand, dealer stands on 17, blackjack 3:2, double on two cards, no split). `ALOBlackjackTable` (subclass of the roulette table, so chips can be exchanged there) at (-1520,760) in the Black Perch hall with a dealer, pass `add_perch_blackjack` (tag `LO_PerchBlackjack`), mesh `SM_LO_BlackjackTable`. Page `UI/SLOMenuBlackjack.cpp` (cards drawn in Slate, dealer hole card hidden until the hand ends). `ServerBlackjack`; `-LOBlackjackSeed=N` fixes the deck under test hooks. A stake in play is lost if the player leaves mid-hand.
- The casino feat is now `CasinoWins` (roulette or blackjack wins).
- Picture tool: `-LOHud -LOHudPages=Board,Blackjack` photographs those pages with sample data (`HUD_0/1.png`); the `-LOCast` crowd now wears the board masks.
- Tests: unit tests 14/14 (new `LastOut.Profile.Board`, `LastOut.Profile.Blackjack`). Routes 62/62 with key-room steps (locked without a key, green key opens and is used, shelves yield loot, raids counted); Settle 47/47 with board steps (refused when unfinished, claim pays cosmetic + Infamy once); Burglar 30/30; Perch 43/43 with blackjack (deal, stand, paid, no move after, cash out).
- Pictures: `Saved/LastOut/Preview/L_RavensGate_Slice_0..3.png` (tunnel doors, storeroom, strongroom, bullion room), `L_BlackPerch_1.png` (blackjack table), `HUD_0/1.png` (board, blackjack page). Sneak peek posted to Discord (HTTP 200, no ping).
- **Full suite `Saved/LastOut/TestLogs/20261204_033618`: PASSED** (all scenarios, Routes 62/62).

## Earlier (2026-12-03, late): money loop and roulette

Owner: keep building to a full game, servers parked, periodic Discord sneak peeks.
- **Money loop** (owner reference rounds 20/23, our own numbers): cash in hand is at risk (arrest of a Raider seizes 25%; half goes to the officer's pending salary). House **laundering desk** (spawned with any house door level; `LOMoney`, base $100k/h, machines +35/+100/+300% bought at the property post), **Transfer** sends clean money to the bank, **bank counter** "Ashford Savings" in the Gatehouse lobby (account $5k, not while wanted), **ATMs** (street, lobby, Black Perch by the lockers). Page `UI/SLOMenuMoney.cpp`, rules `Game/LOGameModeMoney.cpp`, unit test `LastOut.Profile.Money`. Rooftop "ASHFORD REACH" sign in the city.
- **Roulette** (owner: roulette first, blackjack later): `ALORouletteTable` in Black Perch's station hall (`add_perch_casino`, tag `LO_PerchRoulette`), croupier, red neon sign, mesh `SM_LO_RouletteTable`, new `Felt` material. One green zero, 37 pockets; number 35:1, dozen 2:1, even-money bets lose to zero. Chips bought 1:1 with cash and **seized on arrest like cash** (so they are no hiding place). Server picks the pocket (`-LORoulettePocket=N` with test hooks fixes it). Rules `LOCasino` in `LOProfile.cpp`, page `UI/SLOMenuCasino.cpp` (clickable table, stake picker, exchange), unit test `LastOut.Profile.Roulette`, Perch scenario plays one spin.
- **Barter door** (owner reference round 4/5, our own trades): `ALOBarterDoor` on the outside of Black Perch's station hall south wall (`add_perch_barter`, tag `LO_PerchBarter`, mesh `SM_LO_BarterDoor`). Deals in `LOBarter::Deals()` (LOProfile.cpp): 3 wire + $2k = green key; fuel can + 2 wire + $8k = breach charge; 3 signal modules + $10k = decoder; green key + 2 signal + $15k = purple key; 2 parts crates + power cell + $25k = drill; decoder + signal + $30k = hack tablet; purple key + 3 jewellery + $50k = gold key; T3 fuse + 2 power cells + $60k = red fuse. Page `UI/SLOMenuBarter.cpp`. Unit test `LastOut.Profile.Barter`.
- **House wardrobe**: new `ELOStationKind::Wardrobe` with every built house (local (-1450,-600)), mesh `SM_LO_Closet`. Page `UI/SLOMenuWardrobe.cpp` changes hair, hair colour, stubble, shirt, trousers at once (`ServerWardrobe`; face and eyes kept) and also saves to the local settings so the next join keeps it.
- **Tests**: unit tests 12/12. Full suite PASSED with the money loop. After roulette/barter/wardrobe: `RunMultiplayerTest.ps1 -Only ...` (new `-Only` switch) Perch 35/35, Settle 40/40, Burglar 30/30, Cop 13/13, Suspect 11/11 (now checks a quarter of carried cash is seized on arrest). Full suite rerun after the wardrobe: PASSED, all 17 scenarios.
- Pictures `Saved/LastOut/Preview/L_BlackPerch_0/1.png`, `L_RavensGate_Slice_2.png`; sneak peek posted to Discord (no ping).
- Known: bank teller behind Ashford Savings counter is a hard-hat "Worker" and barely visible behind the dark glass (downtown layer only rebuilds with `-LORedoDowntown`). Street ATM and the ASHFORD REACH sign are mostly hidden by palms from the street; no good picture yet.
- **Not ours list**: `LAST_OUT_NOT_OURS.md` (store packs in use, which to replace).

## Earlier (2026-12-03, about 20:50): release push started

Owner sent a release guideline ("finish this game up for release", ROB RUN look and feel). Plan and priority order: `LAST_OUT_RELEASE_PLAN.md`.
- **Ashford Reach**: the city (`L_RavensGate_Slice`, id `RavensGate`) is shown to players as "Ashford Reach" (travel board, HUD fallback, Rook and extraction lines). Internal ids and map name unchanged.
- **State key**: `-LOStateKey=` (or env `LO_STATE_KEY`) on the State. Game servers send it as `X-LO-Key`; register/beat/doc routes refuse callers without it (403). `/travel` and `/status` stay open for players' clients. Copies inherit the key through the environment (not on their command line). PlayLocal and RunStateTest make a fresh key each run; RunStateTest checks saves are refused without it.
- **Dedicated server target**: `Source/LAST_OUTServer.Target.cs` added. Cannot be built with the Epic Launcher engine (no server binaries); needs UE 5.8 built from source. Until then servers run as `UnrealEditor-Cmd -server`.
- **HUD fix**: role disc and action-bubble backgrounds (`Icon("Disc")`) never drew (file is `Slate/LastOut/Disc.png`, not in `Icons/`). Icon now falls back to the parent folder.
- **Downtown walk test**: `Tools/RunDowntownTest.ps1` (one city server + a client with `-LOScenario=Downtown`) walks every door and stair. Fixes it found: Corvid Court front wall had no opening behind its door; flat doors sat on the bedroom partition line (moved to the living-room end, TV against the wall); kerbside planters from `lo_gate_districts` blocked the market arch and motel door (removed by the downtown clear step); market stalls (300 wide, 350 apart) walled off the arches (now two a row between the arches). Test-only teleport tries a ring of spots when blocked; failed steps print where the player got stuck.
- Results: build Succeeded; full suite PASSED 53/53 (before these fixes, after the city); Downtown walk 42/42; State test 15/15 (incl. key refused / status open). Pictures of the market aisle and a flat posted to Discord (no ping; role ID still unknown).
- Full suite re-run after the market/flat fixes: PASSED, 0 failures.
- Not done: no "ASHFORD REACH" sign in the world yet; icon audit (P4) found 61 icons in place, no new ones made; performance of the ~2,700 downtown actors not measured.

## Earlier (2026-12-03, about 21:45 in notes): Raven's Gate downtown, enterable buildings

Owner: "build everything", free rein. Living Core of `L_RavensGate_Slice` rebuilt in place (old solid blocks in the lots removed; gameplay actors untouched).
- `Tools/lo_downtown.py` (new), run by `build_content.py` (pass `add_downtown`, tag `LO_Downtown1`; `-LORedoDowntown` removes and rebuilds only this layer) and `build_art.py` (`models`). Building kit: walls cut around doors/windows on any number of floors, floors with stair openings, 18-step stairs, glass rails, lights, signs.
- Buildings: Lantern Motel + Low Tide bar (pool table, back bar, bartender, 5 rooms upstairs, motel safe), four shops (Marlow & Finch jeweller, Gate Pharmacy, Cask & Copper liquor, Voltline electronics: till, themed shelves, drill safe in the back room, green-key stock cage at Voltline), Corvid Court (3 floors x 4 flats, furnished, stashes), Gatehouse offices (4 floors: lobby, open plan, top-floor server room with purple key, strongroom safe with purple key + drill), Gate Market hall (stalls, cashboxes).
- New robberies (`DT_Objectives`): ShopTill, ShopSafe, JewellerCase, PharmacyShelf, LiquorShelf, TechShelf, TechStock, FlatStash, OfficeServer, OfficeSafe, MarketCashbox. Targets in folder `Gameplay/Downtown`, status light 0.35 indoors.
- New C++ `World/LODoor.h/.cpp`: doors swing (or slide, shops) open when anyone is near; never block people, block bullets/camera; nothing replicated.
- New meshes: SM_LO_Bed, Wardrobe, Sofa, Dining, Kitchen, BarCounter, BackBar, PoolTable, Gondola, ShopCounter, DeskPod, TVUnit, Reception, Till, Safe, ShelfMeds/Bottles/Tech, ServerRack, Dresser, Cashbox.
- Windows use the Fab `AdvancedGlassPack` clean glass (see-through).
- Results: build Succeeded; pictures `Saved/LastOut/Preview/L_RavensGate_Slice_*.png`. First sneak peek posted to the owner's Discord webhook (URL not stored anywhere; owner role ping needs the role ID).
- Not verified: walking every stair in play (built to 20 cm steps, 30 cm treads); NPCs in rooms walk straight lines; about 2,700 new actors (performance not measured). Owner role ID for Discord pings unknown.
- ROB RUN folder (owner's F: drive) is a Unity IL2CPP game with packed bundles. Nothing taken or decompiled: their art/shaders/code are theirs, and Unity shaders don't run in Unreal.

## Earlier: State + instance servers (stages 1-3 of LAST_OUT_SERVER_DESIGN.md), about 20:00

Owner said: build the ROB RUN-style server setup first, then rebuild Raven's Gate in place (shops/market, bank/robbery jobs, motel/hub, apartments/offices).

- **State service** (`Net/LOStateService.h/.cpp`, new): one process per server (`-LOStateService -LOStateName=Cinder -LOStatePort=7700`), HTTP JSON on 7700. Holds every saved document (profiles, the server's world, groups) with revision numbers (stale writes refused), keeps a list of running copies, starts copies itself (ports from 7800), closes empty extra copies, keeps the minimum running. Matchmaking (`LOMatch::Choose`): your party's copy (up to cap+4) > fullest copy with room for the whole party > open a new copy. Seats held 60 s. Caps: Black Perch 24, Raven's Gate 20 (up to 20 copies each), Outskirts 64 (one copy). Overrides `-LOCap_/-LOMin_/-LOMax_<Location>`, `-LOEmptySeconds`.
- **Client side** (`Net/LOStateClient.h/.cpp`, new): `-LOState=host:port` switches profile, world and group saving to the State (`LOProfile.cpp`, `LOBase.cpp`, `LOSocial.cpp`). Without it everything runs the old file way.
- **Game servers** (`Game/LOGameMode`): register with the State, heartbeat every 2 s with who is on, refuse joins past cap+4, close when the State says the copy is no longer needed. Travel terminal, map screen and return-as-settler ask the State for a copy (retries while one opens, message "Opening another copy").
- **Main menu** (`Game/LOFrontEnd`): a server with a State (`FLOServerEntry::State`, or `-LOJoinState_<Id>=`) joins a Black Perch copy through it, party first.
- `Tools/PlayLocal.ps1`: now starts only the Cinder State, which opens the copies. `-Classic` = old four fixed servers. `Tools/RunStateTest.ps1` (new): live State checks.
- Results: build Succeeded; unit tests 9/9 (new `LastOut.State.Match`); `RunStateTest.ps1` 13/13 (stale write refused, party lands together, full copy opens another, empty extra copy closed); `PlayLocal.ps1 -Test` through the State 13/13 (real client tours Black Perch, Outskirts, Raven's Gate, profile saved in `Saved/LastOut/State/Cinder`). Old suite (file mode) `RunMultiplayerTest.ps1` PASSED 53/53. Package not rebuilt.
- Not done / not verified: `DefaultGame.ini` server list still has no `State=` (packaged builds still join the fixed address; PlayLocal passes `-LOJoinState_Cinder`). Party travel with two real clients not tried yet (rules tested by HTTP). Region-wide shared city copies (between Cinder and Saltline) not built: each State runs its own. No login/auth on the State (local only). Front end shows no "joining" text while it retries.
- **Next:** rebuild Raven's Gate in place as a real city (option 1, all interior types).

## Earlier: realistic body detail fixes (about 19:15)

- Realistic men: simple hair pieces dropped (Quantum head is shaved, so all realistic men are bald for now). Armour shows the pack's own vest (`SKM_Bulletproof_Bege`); `SM_LO_VestHeavy` and `SM_LO_Armor3+` add `SKM_Drops_1_Bege` and `SKM_Patch_Back`. The simple armour mesh is hidden on them.
- Recolour: `M_LOQ_*` remade (`lo_quantum.py -LORedo`) with a Contrast step; clothes use Recolor 0.85, Contrast 1.3, shirt gain 12, trouser gain 6.5.
- `Config/DefaultScalability.ini` (new): texture pool 2000 MB (Medium-High), 3000 MB (Epic), 4000 MB (Cinematic), still limited to graphics card memory; anisotropy 16.
- Shot tool: new `-LOPortrait` close-up line-up. Picture runs now render at 100% resolution (`Saved/LastOut/Preview/Shot.ini`). 1080p pictures `L_BlackPerch_0..2.png`.
- Results: build Succeeded, unit tests 8/8. Full suite and package not rerun.
- Owner's next request (2026-12-03): build a real city, exterior and enterable interiors, from the Fab packs and sounds, in the same style as the ROB RUN references (original layout and names, not a copy).

## Earlier: realistic male body (about 18:35)

- Men (players, residents, menu preview) now use the QuantumCharacter pack: `SKM_Jeans` leads the animation, `SKM_Arms`, `SKM_Shirt_RolledUp_Blue` and `SKM_Head` follow (leader pose); ragdoll uses `PA_QuantumCharacter`. Women keep the simple body (no realistic female pack yet).
- `Tools/lo_quantum.py`: SK_Mannequin added to the Quantum skeleton's compatible skeletons (our clips play on it); tintable copies `M_LOQ_Shirt/Jeans/Head/Arms` in `/Game/LastOut/Characters/Quantum` (Recolor + Tint in front of Base Color).
- `Player/LOBody.h/.cpp`: `RealMale`, `RealMaleParts`, `RealMalePhysics`; skin tone, shirt and trouser colour applied to the scanned textures; old face and collar hidden on the realistic body; gun grip uses the mannequin socket offset on `hand_r`; armour and pack pulled in to the shallower chest. If the pack or the materials are missing, the simple body is used.
- `Config/DefaultGame.ini`: `/Game/QuantumCharacter/Mesh` always cooked.
- Results: editor build Succeeded, unit tests 8/8. Pictures `Saved/LastOut/Preview/L_BlackPerch_0.png` (signs, cuffs, ragdoll) and `HUD_0.png` (player).
- Not run: full suite, package. Not verified: Face, Eyes and Stubble choices do nothing on realistic men (one Quantum face). Hand signs' finger shapes on the realistic hands look less clear than before.
- Next: Insurgent / Military bodies for other people need a UE5-to-UE4 skeleton retarget (different spine and neck bones). Owner to decide.

## Earlier: polish pass (2026-12-03, about 17:50)

Newest note. Owner asked for a polish pass toward the ROB RUN screenshots, then said: "dont start this yet finish what you are doing then lets talk about it" about the server design (State + instances, see below). **Next task (owner said yes, 2026-12-03): after the suite and package, swap the character models to the realistic Fab meshes: QuantumCharacter for the player first (retarget our animation and poses to it), then Modern_Insurgent_7 / Military for other people in the world. After that, talk through the server architecture with the owner; build nothing for it until they agree.**

### What was added
- **Hand signs:** Z thumbs up, X thumbs down, C wave, V point, B stop. Replicated (`ALOCharacter::Gesture`, `ServerGesture`), procedural in `LOBody.cpp` (`Gesture`, `Fingers`, `Roll`). Preview buttons on the Character page.
- **Arrested pose:** kneeling, hands behind the back, steel handcuffs (`SM_LO_Handcuffs`, made in Blender by `Tools/blender/lo_bl_props.py`). Detained bodies now stay visible.
- **Death:** limp ragdoll on `PA_Mannequin` (was already in place; checked in pictures).
- **Sounds (`Player/LOSounds.*`):** per-weapon shot layers and outdoor tails, suppressed variants, reload sequences, dry fire, equip, surface-aware footsteps (concrete, dirt, grass, metal, wood) by speed, landing, bullet impacts by surface, 2D hit confirm. All from the Fab sound packs (FreeWeaponSFX, MW_Pistol_SK, Essential_Foosteps_SK, Free_Sounds_Pack, NW_MuzzleFX).
- **Muzzle flashes:** Niagara from NW_MuzzleFX, per weapon class, none when suppressed.
- **Crosshair (`UI/LOHUD.cpp`):** gap follows the true spread cone plus shot kick; ring for shotguns; reload ring; hit markers (white hit, orange head, red kill).
- **Character customization:** face, hair, hair colour, eyes, stubble, shirt and trouser colour (`FLOStyle`, packed into one int; profile, player state and join URL `?Style=`). Preview can turn and sign.
- **Materials (`Tools/lo_pbr.py`):** new `M_LO_WorldPBR` master; the 16 shared `MI_LO_*` world surfaces now use scanned colour and normal maps from SM_Roads_05 and TwinmotionMaterials. To change a surface, edit `SCANS` and rerun.
- **Lighting (`Tools/lo_lighting.py`):** grade on the existing post-process, sky light and fog in the 4 game maps (slightly brighter exposure, more contrast and saturation, warm highlights, AO, sharpen, a little more fog). Safe to rerun. Map backups taken before: `a temporary local folder` (temporary folder).
- **UI:** page-title watermark no longer cut mid-letter (`UI/LOStyle.cpp`).

### Changed files
Source: `Player/LOBody.h/.cpp`, `Player/LOCharacter.h/.cpp`, `Player/LOPlayerController.h/.cpp`, `Player/LOSounds.h/.cpp` (new), `UI/LOHUD.h/.cpp`, `UI/LOStyle.cpp`, `Game/LOFrontEnd.h/.cpp`, `Game/LOGameMode.cpp`, `Player/LOPlayerState.h/.cpp`, `Profile/LOProfile.h`, `Player/LOUserSettings.h`, `Test/LOShotTour.cpp` (new `-LOPoses`), `LAST_OUT.Build.cs` (Niagara).
Tools: `Tools/lo_pbr.py` (new), `Tools/lo_lighting.py` (new), `Tools/blender/lo_bl_props.py`.
Config: `DefaultGame.ini` (sound and muzzle folders always cooked).
Content: `M_LO_WorldPBR`, `MI_LO_*` (16), `SM_LO_Handcuffs`; maps L_Outskirts, L_RavensGate_Slice, L_BlackPerch, L_Opening (lighting values only).

### Results
- Editor build: Succeeded. Unit tests: 8 of 8 passed.
- Pictures: `Saved/LastOut/Preview/` (L_Outskirts_0, L_RavensGate_Slice_0/1, HUD_0..6, L_BlackPerch_0 for poses).
- Full suite: PASSED, Routes 53/53 (logs `Saved/LastOut/TestLogs/20261203_174837`).
- Package: BUILD SUCCESSFUL, `D:\UE_5.8\Myprojects\LAST_OUT\Builds\Windows\LAST_OUT.exe` (log `Saved/LastOut/package.log`). Not played by hand. It compiled while the realistic-body code was being written; without the Quantum materials (not made yet at cook time) it uses the simple body either way.
- Checkpoint saved after the package (note "Polish pass ...").

### Not verified
- Sounds in real play (all pictures run with `-nosound`). Muzzle flash look in motion.
- Hand signs and cuffs as seen by another client over the network (replication is in, not tested with two players).

### Follow-ups (not started)
- Character meshes from Modern_Insurgent_7 / QuantumCharacter / Military (need animation retargeting).
- Cars from VehicleVarietyPack. Military pack is only in the vault cache, not the project yet.
- Voice packs. Server architecture (owner's design, memory note `server-architecture-state-instances`).

## RESUME HERE (2026-12-03, about 15:20)

Newest note. The 14:55 note below still holds.
**Owner:** "once what your working on is done stop working for now until I tell you". Wait for the owner before starting anything new.

### Blender art pipeline (new, working)

- **Blender:** 5.3 is at `D:\blender.exe` and runs headless.
- **Build the props:**
  - Command: `blender -b --factory-startup --python Tools\blender\lo_bl_props.py -- <project>\SourceArt\Blender [SM_LO_Name ...]`
  - `Tools/blender/lo_bl.py` is the modelling kit. It takes game units (cm, +X is the front, +Y is the game's right).
  - It has worn paints with edge wear, grime and bump.
  - It bakes colour (glow mask in alpha), a normal map (OpenGL) and an ORM map at 1024.
  - It renders `<Short>_preview.png` and exports the FBX into `SourceArt/Blender/<SM_LO_Name>/`.
- **Bring them into UE:**
  - Run `Tools/lo_blender.py` through the python commandlet, optionally with `-LOOnly=SM_LO_A,SM_LO_B`.
  - It imports into `/Game/LastOut/Meshes/<SM_LO_Name>`, puts the textures in `/Game/LastOut/Textures/Baked`, and makes the instance `MI_LO_B_<Short>` of `M_LO_BakedPBR`.
  - A Blender model replaces a Geometry Script model of the same name.
- **Axis check:** passed (`/Game/LastOut/Dev/SM_LO_AxisTest`). Blender +X is UE +X, Blender +Y is UE −Y, and the scale is right.
- **Fixed on the way:**
  - Old primitive UVs had exported as channel 0. The kit now keeps one fresh UV set.
  - The first master material (`M_LO_Baked`, now deleted) never compiled: its sRGB slot had a linear default texture.
- **First props:**
  - `SM_LO_KeyBox`: a post-mounted key cabinet. It is now the garage station art, replacing `SM_LO_KioskBlue`.
  - `SM_LO_FuseBox`: a security box with four coloured fuses and a main switch. It is the new `Panel` component on every house door station, 150 cm to the right of the door.
- **Pictures:** a new `-LOPlots` mode for the picture runs (`LOShotTour`, `ALOPlot::ShowBuiltForPreview`) builds the first plot and photographs its door and garage. `Saved/LastOut/Preview/L_Outskirts_0.png` and `_1.png` were checked; both props look right in game.

### Results

- Editor build Succeeded. Unit tests 8/8.
- **Not run since these changes:** the full suite, packaging and a checkpoint. The last checkpoint (14:57) does not include the Blender work.

### Fab

- The owner added Fab items to their account library only. `C:\ProgramData\Epic\EpicGamesLauncher\VaultCache\FabLibrary\listings_v1.db` is empty and nothing is in Content.
- They need adding to the project through the Epic Launcher or the editor's Fab window, and that is the owner's step.

**Exact next task:** wait for the owner. When told to continue:
1. Run the full suite, package and save a checkpoint.
2. Then more Blender props (mailbox, storage rack, workbench, door) or the key rooms, as the owner chooses.
## RESUME HERE (2026-12-03, about 14:55)

Newest note. Older notes below still hold where this one does not change them.

**Owner instruction:** use the ROB RUN screenshots as the visual reference and rebuild the look as military-themed cops vs robbers. Free rein. Keep feeding in ROB RUN features with our twist. No play test unless asked.

### Built since the 10:50 note

**UI art (`Tools/MakeUiArt.ps1`)**
- Draws every PNG in `Content/Slate/LastOut`: grime, camo, buttons, tiles, brackets, fades, vignette, hazard stripe, logo, and about 60 icons.
- Swap any PNG to change the art.
- Packaging stages it with `DirectoriesToAlwaysStageAsUFS` "Slate/LastOut".

**Shared style (`UI/LOStyle.h/.cpp`)**
- The palette, fonts, brushes and item icons.
- Building blocks: slanted buttons, menu rows, chips, rarity tiles, cards, page titles.

**Menus**
- Restyled in the military look: tabs Gear / Logistics / Party & Clan / Codex / Settings, with chips for cash and Infamy.
- The Black Market has Gear, Vehicles and Construction tabs.
- New Codex page on K, with EFFECTS and TIPS.
- Front end: logo, menu rows, news cards, DEPLOY button, Settings page, and restyled Character and Servers pages.
- The state map is drawn as a flat chart.

**HUD (`UI/LOHUD.cpp`)**
- Minimap with pictogram badges, plus a compass.
- Cash, role and wanted chips; an objective card; a player card.
- Hotbar with key caps, interaction prompt cards, and key hints along the bottom.

**Breaching**
- Door defence = door level (minimum 1) + fuses.
- Breaching tools: Lock Decoder 1, Field Hack Tablet 2, Shaped Breaching Charge 3. They are used up; the smallest tool that finishes the job is used first.

**Keys and safes**
- Keys: KeyGreen, KeyPurple and KeyGold are loot only for now.
- `ALOSupplyTarget` has `RequiredKey` and `bNeedsDrill`.

**Cargo**
- MedicalCargo, WeaponCase and ArmouryCrate can be sold sealed, or cracked on the workshop.
- The recipes have Extras.
- Each workshop level above what a recipe needs makes it 35% faster.

**Clothing**
- Settlers: green tops and brown trousers.
- BLUEFOR: light blue shirt and navy trousers.

**Security system (new)**
- Fuses `FuseT1` +1, `FuseT2` +2, `FuseT3` +3, and `FuseRed` +5. Only one red fuse counts per box.
- Sockets by house tier: T1 2, T2 3, T3 4.
- Plot actions FitFuse and PullFuse.
- A SECURITY SYSTEM section on the plot page.
- Fuses are sold in Logistics > Kit. The red fuse is 4% loot from the Exchange deposit boxes until gold key rooms exist.
- Breaching takes 6 s per defence point.

**Vehicle papers and key box (new)**
- `PapersHauler`, `PapersKestrel` and `PapersBulwark` (1x2, unsellable) are given when a vehicle is bought.
- The garage key box holds 2 papers per garage level. Anyone who may use the house can take out a vehicle filed there.
- The Yard Runner shows as "Rent: free".
- Retrieve removes your vehicle from the world and leaves its trunk goods where it stood.
- Plot actions KeyIn, KeyOut and Retrieve.
- On the Vehicles page, the garage mode shows when no motor pool is within 6 m.

**Heist test fix**
- The test pressed E 6 ms after the glass case finished, before the client saw it end, so the press only cancelled.
- The test now waits until the player is not busy.

### Changed files

- **Source/LAST_OUT:**
  - `UI/LOStyle.*`, `UI/SLOMenu.*`, `UI/SLOMenuGear.cpp`, `UI/SLOMenuWorld.cpp`, `UI/LOHUD.*`
  - `Game/LOFrontEnd.cpp`, `Game/LOGameMode.h`, `Game/LOGameModeWorld.cpp`
  - `Core/LOTypes.*`
  - `World/LOBase.*`, `World/LOWorldActors.*`
  - `Player/LOPlayerController.*`, `Player/LOCharacter.cpp`
  - `Test/LOShotTour.cpp`, `Test/LOTests.cpp`, and the Heist test.
- **Tools:** `lo_arms.py`, `build_content.py`, and the new `MakeUiArt.ps1`.
- **Config:** `DefaultGame.ini` (staging, cargo recipes).
- **Notes:** `LAST_OUT_ROBRUN_REFERENCE.md`, rounds 22 to 32.
- **Maps:** no map changes. Data tables were rebuilt with `-LORebuildData`.

### Results

- Editor build Succeeded. Data rebuilt: 0 errors.
- Unit tests 8/8. `LastOut.Base.Rules` now covers the fuse rules.
- **Full suite `Saved/LastOut/TestLogs/20261203_144149`: PASSED, 17 scenarios, Heist 18/18.** The two runs before the test fix failed only Heist step 9, for the reason above.
- HUD and menu pictures were checked earlier this session: HUD, gear, Black Market, Codex, Character, Servers.

### Not verified

- **Not seen on screen yet:**
  - the Security System section;
  - the key box section;
  - fitting or pulling fuses;
  - filing papers;
  - Retrieve.
- **No scripted test covers:**
  - a fused door raising the breach cost;
  - a clan mate taking a vehicle from the key box.
- **Old saves:** owners who bought a vehicle before papers existed have no papers. They still use the motor pool.
- **Not built yet:**
  - Key rooms are not placed on any map.
  - The laundering desk.
  - Camo pattern in the cloth material, BLUEFOR helmet and lettering.

**Later (owner):** a mailbox at the house with a MAIL page for news, Black Market deals, and wipe and restart notices. See reference round 32.

**Exact next task:**
1. Place green, purple and gold key rooms (drill safes; the red fuse in gold rooms).
2. Take pictures of the plot page with fuses and the key box.
3. Then the laundering desk.

If the owner installs Blender, set up a headless Blender art pipeline.
## RESUME HERE (2026-12-03, about 10:50)

Newest note. The 09:40 note below still holds where this one does not change it.
**Owner instruction:** "make me a full game that resembles ROB RUN just with our twist". Keep building and saving, no play test unless asked.

### Added: Harbour Exchange bank job (Raven's Bay, north end of the seafront)

- Four jeweller's cases (4 s each, Cut Stones), a vault door drilled in 24 s (12 s with a Yard Drill), then a gold rack,
  a cash table and deposit boxes inside that refuse until the door is open. New items: Cut Stones, Bundled Notes, Exchange Gold.
- `ALOVaultDoor` (in `World/LOWorldActors`): swings open, closes after 300 s only once nobody is within 7.5 m.
  `ALOSupplyTarget::LockedBy` and `StatusBrightness` are new.
- An alarm panel round the side, a camera inside, a guard outside. It sits in the safe Living Core, so only the raiders
  who start a job there can be fought, the same rule as the Grid Store. The extraction is at the far east end.
- Map tags LO_Exchange1 and LO_Exchange2, script `Tools/lo_exchange.py`. It replaced the north mint hotel.
- **Also:** sea sound along the beach (`S_LO_Sea`, our own synthesised loop), clean cloth for parasols, awnings and stall roofs,
  cloth instead of car paint on the blue and wine vests, no dents on glass and car paint.

### Results

- Editor and game targets built, unit tests 8/8.
- **Full suite `Saved/LastOut/TestLogs/20261203_102405`: PASSED, 17 scenarios.** New Heist 18/18 (case, locked gold,
  drilled door, gold, walk out). No refused moves.
- Packaged client against an editor server: Heist 18/18. It showed the pistol and rifle models were not cooked;
  `/Game/Weapons` is now in `DirectoriesToAlwaysCook` and the package was rebuilt: BUILD SUCCESSFUL, no missing files on a Black Perch picture run.
- Frame times, 1280x720, RTX 3080, one offscreen client: 5.3 to 9.1 ms (about 110 to 190 fps). The seafront is the heaviest view.

### Not verified

- The vault closing again (needs 300 s), a crew of several players on the job, BLUEFOR response at the bank.
- The palm frond that shows through one vault corner in a picture was not fixed.

**Exact next task:** more of the ROB RUN loop with our twist: getaway vehicles at the bay, a second heist in the Outskirts,
and a map screen showing which jobs are open.

## RESUME HERE (2026-12-03, about 09:40)

This note is newer than everything below it. Where they disagree, this note is right.
**Owner instruction:** keep building and saving without waiting for play tests. Do not open a play test unless asked.

### Results

- Editor and game targets: `Result: Succeeded`. Unit tests 8/8.
- **Full suite `Saved/LastOut/TestLogs/20261203_092453`: PASSED, 16 scenarios.** Routes is now 53 steps (pier, beach and promenade added).
- The run before it (`20261203_091227`) failed Routes step 45: a bench stood in front of the pier. The bench and one at the beach gap were removed.
- **Driving fix:** after leaving a vehicle the server refused movement for as long as the ride had lasted ("Too far away" in the owner's play test).
  Fixed in `ALOCharacter::OnMovementModeChanged`. **Correction:** the suite reported as passed at 02:25 already had 751 refused moves on Server E.
  Now 0 on all five servers, and the suite fails above 20 per server.

### What was added

- **People:** `Tools/lo_head.py`, `lo_body.py`, `LOBody`: six faces, five hair styles, collars, reshaped clothes and boots.
  Art rebuilds need `-LORebuildArt -EnablePlugins=MetaHumanCharacter`.
- **Trucks:** `Tools/lo_trucks.py`: Ridge Hauler, Bulwark, big wheel.
- **Raven's Bay** (west end of `L_RavensGate_Slice`, safe Living Core zone): hotels, coast road, promenade, beach, sea, pier, marina, skyline.
  `Tools/lo_bay.py`, map tags LO_Bay1 to LO_Bay4. The old west wall is gone.
- **Outskirts:** petrol station, water tower, power lines, billboards, far city (tag LO_Country1). The station is scenery only.
- **All three maps:** modelled mountains. New market stall with produce.

### Whose art it is (addition)

- The head shape comes from Epic's MetaHuman template in the local engine, and the hair is grown from that scalp. Skin and eye materials are ours.

### Not verified

- Anything above by hand. Frame rate with the bay, the new heads (about 12,000 more triangles each) and many players.
- Sea, boats and pier on a second machine. Sound at the beach (no sea sound yet).
- The older "Not verified" and "Not built" lists below still apply, except that the play test logs have now been read.

### Packaged Windows build (about 09:45)

- `D:\UE_5.8\Myprojects\LAST_OUT\Builds\Windows\LAST_OUT.exe`, Development, about 1.1 GB. Log: `Saved/LastOut/package.log`.
- The first package had no body animations (loaded by name in code). Fixed with `DirectoriesToAlwaysCook` in `Config/DefaultGame.ini`.
- The fixed package: Black Perch picture shows animated people, no skipped files, and as a client (no picture) of an editor-run server it
  passed Routes 53/53. The full suite was not rerun after this config change.
- It is a client only. Servers still run from the editor, so `Tools\PlayLocal.ps1` is still the way to play. A packaged server needs a
  source-built engine. The menu, opening and server list of the package were not tried.

**Exact next task:** sea sound, cleaner paint on new objects, less glossy vests, then frame rate with the bay.

## Earlier note (2026-12-03, about 02:40)

**State:** every planned system has a first full version. Gear tiers, unlock tree, ragdoll, run-overs, the holding cell and the new look are in.
**Waiting for the owner to come back and ask for a play test. Do not open one before that.**

### Results

- Editor and game targets: `Result: Succeeded`. Unit tests 8/8 (`Saved/LastOut/TestLogs/unit_latest.log`).
- **Full suite `Saved/LastOut/TestLogs/20261203_022516`: PASSED, 16 scenarios.** Raider 49, Bluefor 16, Perch 22, Shift 25, ShiftMate 13, Cop 13,
  Suspect 9, Sneak 15, Settle 31, Burglar 30, Gear 44, Driver 27, Walker 11, Disconnect 7, CrashRejoin 4, Routes 45. No server errors listed.
- The run before it (`20261203_014445`) failed Disconnect step 7. Cause: the test counted a bag the Gear scenario had left elsewhere on the same
  server. The check now counts within 10 m of the drop. Game code for dropped loot was not changed.
- Rendered client `focus_20261203_023706`: title, opening steps 0 to 4, server list, login on the Black Perch server.
- Raven's Gate street at 1280x720 on the RTX 3080, one offscreen client: roughly 130 fps or more, worked out from log frame numbers.

### What was added since 01:00

- **Gear and unlocks:** `Tools/lo_arms.py`, DT_Unlocks (38 nodes), BP_Outfitter, gear menu, worn slots. Ammunition cannot be sold back.
- **Road rules:** run-overs, ragdoll, holding cells on both maps. Scenarios in `Test/LOTestGear.cpp`.
- **Look:** `Tools/lo_city.py` (streets, shops, cells), `Tools/lo_real.py` (cars, buggy, wrecks, pistol, rifle, palms, trees, hedges), finer road,
  ground, plaster, metal and concrete textures, balconies and corner trim on houses, brighter sun.
- **Vehicle rows** (`Config/DefaultGame.ini`) have WheelFront, WheelRear, WheelRadius, SeatShift and bClosed, so a new car model needs no code.
- Maps saved: `L_RavensGate_Slice`, `L_BlackPerch`, `L_Outskirts`, `L_Opening` in `/Game/LastOut/Maps`. `L_FrontEnd` was kept as it was.

### Whose art it is

- **Epic's Unreal template content, not original:** sports car, off-road buggy, pistol, rifle, body animations and the mannequin bodies under the
  characters. The cars were copied from the local engine by `Tools/CopyEngineArt.ps1`. Nothing was downloaded. Wrecks use the same car body.
- Everything else is generated by the scripts in `Tools`. No ROB RUN assets.

### Not verified

- Any of it by hand since the new look. Car handling with the new models, ragdoll in a picture, sound.
- Looks still simple: Ridge Hauler and Bulwark (own models), faces and clothes, market stalls, the hills.
- Frame rate in a full fight, at higher resolutions, or with many players.
- Clans over the network, private plots, transfers, demolishing, trunk deliveries, territory income over the network, buying a vehicle.
- Remote machines, silent connection loss, save failure over the network, packaged build, restoring any checkpoint.
- The owner's 22:42 playtest logs were not reviewed.

### Not built

- Real accounts and matchmaking. Identity, JSON saves and addresses are **test only and not secure**. 5,000-player servers. Saltline in `PlayLocal.ps1`.
- Wipes stay disabled until the owner sets the schedule and scope.

**Exact next task:** when the owner asks, start `Tools\PlayLocal.ps1` and fix what the play test shows.

## Earlier note (2026-12-03, about 01:00)

The sections further down are older than this note. Where they disagree, this note is right.

**State:** every planned stage has a first full version, with original art. The owner's hand playtest is next.

Checkpoints: `D:\UE_5.8\Myprojects\LAST_OUT\Checkpoints\LASTOUT_<date>_<note>.zip`, made by `Tools\SaveCheckpoint.ps1 -Note <words>`.
None of the zips has been restored as a test.

| Stage | State |
|---|---|
| Police: kits have value, arrests, shifts, salary, four ranks | Built, multiplayer tested |
| Alarm panels, cameras, heat, mask delay, fence | Built. Sneak scenario passes 15/15 |
| Parties and clans | Built. Rules unit tested, parties tested over the network, clans not |
| Outskirts: plots, storage, workshop, vehicles, territory, dead drop, raids | Built. Settle 31/31, Burglar 30/30 |
| Menu, character look, opening, server list, travel | Built. A scripted rendered client went from the title through to joining Black Perch |
| Models, textures, people, animation, sounds | Built and looked at in game pictures (list below) |

### Results on the final maps

- **Full suite `Saved/LastOut/TestLogs/20261203_004338`: PASSED, 13 scenarios.** Raider 49, Bluefor 16, Perch 22, Shift 25, ShiftMate 13, Cop 13,
  Suspect 9, Sneak 15, Settle 31, Burglar 30, Disconnect 7, CrashRejoin 4, Routes 45. No server errors listed.
- The run before it (`20261203_003224`) failed on Routes step 19 only. Scenery meant to be walk-through was solid in all of Raven's Gate. Fixed
  in `build_content.py` (`set_collision_profile_name("NoCollision")`), then all five maps were rebuilt.
- `Tools\PlayLocal.ps1 -Test`: 13/13. Travel between Black Perch, Outskirts and Raven's Gate on the launcher's own servers.
- Unit tests 7/7. Editor and game targets: Succeeded. The Tour scenario and `-Test` switch were added after the full suite ran; nothing else was.

### Art (all replaceable)

- People: `Content/LastOut/Characters/SKM_LO_Male` and `SKM_LO_Female`, clothed copies of the engine mannequins made by `Tools/lo_body.py`. Faces,
  hair and clothes are painted by `M_LO_Person`. Swap them on `ULOBodyComponent` (MaleMesh, FemaleMesh, MaleMaterial, FemaleMaterial).
- About 56 meshes in `Content/LastOut/Meshes`, 10 surface textures, `MI_LO_*` (world) and `MI_LO_P_*` (props). Scripts: `lo_textures`,
  `lo_materials`, `lo_model`, `lo_props`, `lo_gear`, `build_art`. Run `build_art` before `build_content`.
- Animations, rifle and pistol are the engine's template assets, not original work. Everything else is generated here; nothing was downloaded.
- New one-shot sounds `S_LO_Shot`, `S_LO_Step` with attenuation.
- `-LORebuildArt` regenerates art. `-LORebuildMap`, `-LORebuildPerch`, `-LORebuildOutskirts`, `-LORebuildFrontEnd`, `-LORebuildOpening`
  regenerate a map and **discard manual edits to it**.
- Pictures of a running map: `-LOShots=x,y,z,yaw,pitch;...` and `-LOCast` (`Test/LOShotTour`, off in Shipping). `preview_shots.py` gives wrong
  pictures; do not use it.

### Not verified

- Any of it by hand since the art went in. Combat feel, vehicle handling, vehicles and the seated pose inside them in a picture.
- Sound: nobody has listened to it.
- Last menu changes (lighter background, skin swatches) and signs that turn to the player: compiled, not looked at.
- Clans over the network, private plots, transfers, demolishing, trunk deliveries, territory income over the network, buying a vehicle.
- Frame rate, remote machines, silent connection loss, save failure over the network, packaged build.

### Not built

- Real accounts and matchmaking. Player identity, saves (JSON) and server addresses are **test only and not secure**.
- 5,000-player servers. Each map is one small process; nothing has been load tested.
- The Saltline server is listed but `PlayLocal.ps1` only starts Cinder.
- Wipes stay disabled until the owner sets the schedule and scope.

**Exact next task:** owner plays it (`Tools\PlayLocal.ps1`) and lists the small changes.

**Kits have value now.** The older lines below that say free kits are worth nothing are out of date.
## Where it stood before

- **Milestone 1** (compact Raven's Gate slice): built, tested, played by hand. Restore point `LASTOUT_milestone1.zip`.
- **Black Perch, first version:** built, tested, played by hand. Restore point `LASTOUT_milestone2_blackperch.zip` (made before the
  Raven's Gate work below; file count checked 79/79, not hash-checked). Both zips are in `D:\UE_5.8\Myprojects\LAST_OUT`.
- **Fuller Raven's Gate:** built, scripted tests pass, checked in a rendered client. Not yet played by hand. Spire, Underworks (3 ramps,
  tunnels, bunker), medical post, Grid Store, Post 4, rail freight, Raider staging, second housing row, 12 walking NPCs, ambient sound.
- Everything is graybox. Art and animation come later and do not change the rules.

**Exact next task:** owner plays the fuller Raven's Gate by hand and listens to the sound; fix what that shows. Then alarms and cameras
(roadmap 1). Read `LAST_OUT_ROBRUN_REFERENCE.md` first.

## Owner decisions

| Decision | Status |
|---|---|
| **Selling needs a mask on.** Replaces the protected-Settler market in the original brief. | Built |
| Masking up gets an animation and a delay of a few seconds. Instant is fine for testing. | Planned |
| Alarms and cameras that can be disabled, and that alert BLUEFOR if not | Planned |
| **Systems set up the way ROB RUN is**, applied as each one is built. Own world, names, art and numbers. See `LAST_OUT_ROBRUN_REFERENCE.md`. | Ongoing |
| **World flow like ROB RUN's:** menu, character look, opening, pick a server, instanced start, map. Outskirts persistent and shared per server; Raven's Gate instanced, fresh on each rejoin. Details in the reference file. | Raven's Gate return built; rest planned |
| Wipe schedule and reset scope. Automatic wipes stay disabled (`bAutomaticWipesEnabled=False`). | Undecided |

How the masked selling rule works (implementation choices made to fit it, change on request):

- The player must be masked at the market, with no active incident and no contested loot. Goods must still come from a completed extraction.
- Masks are now allowed in the Living Core, because the market is there. They are still refused at Black Perch.
- A calm masked player in a safe zone cannot be hurt by anyone. A hot Raider there still can be.
- `bMarketRequiresMask=False` in `DefaultGame.ini` restores the original rule.

## Play it

```powershell
powershell -ExecutionPolicy Bypass -File "D:\UE_5.8\Myprojects\LAST_OUT\LAST_OUT\Tools\PlayLocal.ps1"
```

Starts Black Perch, two Raven's Gate servers and two game windows. Players begin at Black Perch. Close the windows to stop everything.
Menu text scales with the window, so maximise it to read the locker and inventory.

Controls: WASD, Shift run, Space jump, left mouse fire, E interact (rebindable), M mask, Tab inventory, O settings.
Loop: Rook, kit, locker, TRAVEL BOARD, Raven's Gate, through the gate, M, raid, THE ROAD OUT, Return as Settler, M at the MARKET, sell,
then the TRAVEL terminal behind the arrival point goes back to Black Perch.

## Saved maps and assets

- Maps in `Content/LastOut/Maps/`: `L_BlackPerch` (default game map), `L_RavensGate_Slice` (editor and server default map)
- Tables: `Content/LastOut/Data/` DT_Items, DT_Objectives, DT_Zones (new: zones Underworks, Spire; items SignalModule, FieldOptics, PlateSet; objectives GridStore, SignalRoom, BunkerCache, MilitaryPost)
- Blueprints: `Content/LastOut/Blueprints/` BP_SupplyTarget, BP_LootContainer, BP_ExtractionPoint, BP_DutyTerminal, BP_MarketTerminal,
  BP_Rook, BP_Locker, BP_TravelTerminal, BP_MedicalPost, BP_LOCharacter, BP_LOPlayerController, BP_LOGameMode
- Materials: `Content/LastOut/Materials/` M_LO_Surface and 16 MI_LO_* instances (swap these to replace the look)
- Sounds: `Content/LastOut/Audio/S_LO_Generator|Wind|Spire|Underworks|Fire`, original loops made by `Tools/lo_sounds.py` (WAVs in `SourceArt/Audio`)
- `Tools/lo_gate_districts.py` adds the Raven's Gate districts once. The map was then patched in place and the script kept in step.
- `Tools/build_content.py` creates missing assets and keeps existing ones. **`-LORebuildMap` (Raven's Gate) and `-LORebuildPerch`
  (Black Perch) regenerate that map and discard manual edits to it.**

## Code (Source/LAST_OUT)

| Folder | Contents |
|---|---|
| Core | Types, grid inventory rules, table rows, project settings (kit, locker size, destinations, market rule) |
| Profile | Saved profile, store interface, TEST file store, extract/sell/locker/kit rules |
| Interaction | Press/Hold interaction, timed and checked by the server |
| Player | PlayerState (role, inventory, locker, atomic commit), character, controller, user settings |
| Game | Game mode: sessions, roles, incidents, loot, death, extraction, travel handoff, trade, kit, locker |
| World | Zone volume, supply target, loot container, extraction point, terminals, Rook, locker |
| UI | HUD (with Rook's guide marker), menus (inventory, market, settings, extracted, Rook, locker, travel) |
| Test | Scripted test clients, unit tests |

### Changed in the latest session

- New: `World/LOAmbientNpc`, `ALOMedicalPost` in `World/LOWorldActors`, `Tools/lo_gate_districts.py`, `Tools/lo_sounds.py`.
- Changed: `LOCharacter` (Heal), `LOPlayerController` (test hurt hook), `LOTypes`, `LOProfile`, `LOGameMode`, `LOTests`, `LOTestDriver`
  (Routes), `build_content.py`, `RunMultiplayerTest.ps1`.
- **Kit loophole closed:** free kit items are worth nothing and are lost on death. Before, dropped kits paid BLUEFOR a bounty (seen in the
  owner's playtest).
- Found and fixed in the visual check: 3 NPCs walked through buildings and one clipped a lamp post, dark tunnel stretch, hidden Spire and
  Post 4 signs, tight Grid Store entrance.

## Build result

- `LAST_OUTEditor` Win64 Development: Succeeded
- `LAST_OUT` (game) Win64 Development: Succeeded
- Packaged/cooked build and dedicated server target: **not made**. Servers here are uncooked editor binaries run with `-server`.

## Observed test results

Multiplayer run `Saved/LastOut/TestLogs/20261202_222649`: PASSED. Raider 49/49, Bluefor 15/15, Perch 22/22, Disconnect 7/7,
CrashRejoin 4/4, Routes 45/45. The run before it failed on a new test waypoint that went through rubble; the test path was corrected.

| Area | Observed |
|---|---|
| 1 Roles | Settler default, mask on and off in the Core, Raider and BLUEFOR roles seen across clients |
| 2 Press E | Press starts, second press cancels, leaving range cancels, Hold early release grants nothing, completion works |
| 3 Loot and alert | Contested loot lands in the grid; on-duty BLUEFOR client receives the alert |
| 4 Raider death | Killed by BLUEFOR weapon, inventory gone, BLUEFOR player recovers the dropped goods |
| 5 Extraction | Secures once. Clean disconnect and killed process both leave loot unsecured, in one container |
| 6 Return and sell | Different instance; refused unmasked, sold once when masked, retry paid nothing more, proceeds kept |
| Black Perch | Mask refused, kit given once and only at Rook, locker store and take, locker refused from a distance, closed Outskirts refused |
| Raven's Gate routes | Walked with normal movement: all three ramps, tunnels, bunker, Spire to the deck, Post 4, Grid Store yard. Some hops between them are test teleports. All four new targets raided. Medic refuses the healthy and heals the hurt |
| Travel | Perch to Raven's Gate and back keeps goods, locker and proceeds; a robbed instance is not offered again |

Other observations:

- Unit tests 4/4 passed: Inventory.Grid, Profile.Keys, Profile.Locker, Profile.Settlement.
- **Owner's hand playtest of milestone 1** (server and client logs, 21:28-21:32): on and off duty, masked, raided the Fuel Depot,
  extracted 2 items, Return as Settler, sold for 160 through the real menu. No game errors in those logs. This was before the new rules.
- **Owner's hand playtest of Black Perch** (logs, 22:00-22:03): both players took kits and travelled, one went on duty, the other masked and
  died, goods were handed in. No game errors.
- Rendered Routes client (45/45): lighting, signs and raid prompts checked in screenshots, and one worker NPC seen walking.
- NPC routes traced against the map: none blocked.
- `PlayLocal.ps1` with three servers: both windows logged in at Black Perch, existing 160 scrip was kept, launcher cleaned up.
- Rendered screenshots checked: Black Perch yard, Rook's menu, locker, travel board, Raven's Gate travel terminal.
- PIE with a dedicated server and 2 clients joined and closed cleanly in the previous session. Not repeated since.

### Limits of the scripted test

- One machine, clients without rendering.
- Scripted clients send real key events, but move between places with a test teleport. The Settler death uses a test kill hook.
- Menu actions (kit, locker, travel, sell, return) are called as server requests, not through menu clicks.
- The killed-process case was noticed in about 1 second because the closed local socket reported it. It is not a silent network dropout.

## Unverified

- Fuller Raven's Gate by hand; the ambient sounds have not been heard by anyone
- `PlayLocal.ps1` on the new map
- Masked selling by hand (the safe-zone damage rule now has a unit test)
- BLUEFOR against Raider by hand, combat feel
- Inventory moving, backpack, settings screen, key rebinding
- Remote machines (silent connection loss on one machine is covered by CrashRejoin)
- Secured gear dropping on Raider death
- Packaged build, performance

## Known issues and test-only parts

- **Test identity:** `?PlayerKey=` is chosen by the client and is insecure. Production needs an authenticated platform ID.
- **Test store:** JSON files in `Saved/LastOut/Profiles`. Replace through `ILOProfileStore`.
- **Test matchmaking:** fixed addresses (`-LOFreshInstance=`, `-LOTravel<Id>=`, `-LOSelf=`). After one player extracts, two players can be
  sent to different Raven's Gate servers.
- Free kit items (Med Kit, Rations) sell for nothing on purpose; both can be used.
- Plain PIE has no other servers, so travel and Return as Settler only show a message there.
- `-game` and `-server` runs log Python and GameFeatureData errors from the editor-only AI toolset plugins. The tests pass with them present.

## Roadmap

1. Alarms and cameras; mask-up delay and animation
   Order against this is open: main menu, character look, server choice (saves become per server), world map, instance filling
2. Parties of four and clans, with shared property permissions
3. The Outskirts: plots, storage, workshops, vehicles
4. Trade/fencing, production, base raids, territory income
