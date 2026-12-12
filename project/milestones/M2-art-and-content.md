# M2: Art and content match

## Goal

Make every map and room match the owner's reference screenshots: clean, bright, slightly stylised.

## Done when

- [ ] House room has the bed with teal bedding and warm lamps
- [ ] Black Market screen matches the reference layout
- [ ] Chain-link fences look right
- [ ] All maps pass the multiplayer suite after the art pass

## Issues

- (none yet)

## Progress log

- 2026-12-05: milestone created with the Git and GitHub setup.
- 2026-12-05: licence check of Content/LastOut; our own assets added to the repo, third-party and Epic template ones kept out.
- 2026-12-05: texture clean pass: photo surfaces mostly repainted in the palette (new PBR2 masters), smooth paint,
  plain timber, fewer decals (cracks only, none in Black Perch). Multiplayer suite not rerun (materials and decals only).
- 2026-12-05: realistic female tuned to the owner's close-up: skin matched to the male scan (measured), white tank
  and orange shorts read true, finer fabric. Garment and hair meshes still to do.
- 2026-12-05: female detail pass: body and garments subdivided, straight hems, skin pores, denser hair pieces.
- 2026-12-05: female garments and hair after the close-up: cropped ribbed tank, loose shorts with waistband and
  drawstring, new side-swept pixie hair (Hairs = 7). Fixed dark flecks on fair hair. Front-end auto test passes.
- 2026-12-05: Raven's Gate expanded to the owner's three-island layout (about 2 km2): FOB Bravo, Command Key
  fortress, east island districts, bridges; layout and ground textures only (Tools/lo_islands.py).
- 2026-12-05: Raven's Gate buildings are walk-in (floors, stairs, roofs, doors, loot spots); Command Key
  yard sheds and crates, and a four-room bunker whose doorways wait for green, purple and gold key doors.
- 2026-12-05: island POI loot by the key ladder (Tools/lo_isle_loot.py): key doors on the bunker rooms, the
  data center (purple) and a new BLUEFOR gold vault; checkpoint, helipad, police, clinic and yard loot spots.
- 2026-12-05: shared loot pools (Tools/lo_loot_pools.py): spots of a kind drop the same gear by access tier,
  value-neutral, loot tier checks still 0.
- 2026-12-05: shelves, counters and containers to loot in every walk-in island building (Tools/lo_loot_spots.py,
  2075 spots, sent only to nearby players); loot prompts show the spot's name over the action.
- 2026-12-06: island dressing: North Woods forest, Boat Exfil deck and boat, Convoy Exfil trucks
  (Tools/lo_isle_dress.py); Command Key outpost booths, searchlights, nests and alarm beacons clear of
  the guard beats (lo_isle_outpost.py); Bravo Town street with six shops (lo_isle_town.py); 808 solid
  furniture pieces in island rooms (lo_isle_rooms.py).
- 2026-12-06: anti-farm loot data on 31 spots (random picks, restock times and picked-clean restocks,
  less for repeat raids); guard drop rows GuardOutpost and GuardVault; shop prices checked against loot values.
- 2026-12-06: shoulder aim and sights, crouch, no fire while sprinting or airborne; 12 guards at the
  Command Key outpost and bunker; building alarms (server-wide for vaults and the data center); trunk
  cargo case limits. Multiplayer 579/579 + Sentry 18/18, downtown 51/51, unit 21/21.
- 2026-12-07: outpost loot: six crates and gun racks behind the Command Key sandbag nests, past the
  guard beats (lo_isle_loot.add_outpost_loot).
- 2026-12-11: a back-room safe in each of the six Bravo Town shops, loot scaled to the store (pawn and gun
  store richest, food poorest); raids ring the shop alarm (lo_isle_loot.add_town_safes, lo_loot_pools.TOWN_SAFES).
- 2026-12-11: loot rows for dead NPCs (NpcSettler, NpcWorker, NpcGuard), pocket-sized so killing never beats raiding.
- 2026-12-11: Bravo Town shop safes taken out again (the town is in the safe area; robbing stays outside the wall).
- 2026-12-07: island flats: the sofa faces the TV on every ground floor (118), and 38 get a kitchen
  on a free wall; most small houses have no wall free (stairs, door lane, loot spots).
- 2026-12-11: a "Sight" socket on all 33 SM_LO guns and measured sight offsets for the 6 pack guns
  (lo_arms.sights, PACK_SIGHTS); outpost beacons tagged AlarmBeacon so the alarm bells flash them.
- 2026-12-11: alarm bells strobe the outpost beacons red; down the sights the gun is held up to the eye
  (sight on the centre dot); item rows carry SightOffset; new IsleLoot test 15/15, Gear 50/50, Sentry 20/20.
- 2026-12-11: see-through red dots and open scope tubes on the SM_LO guns, all 33 rebuilt from current code;
  Sight sockets taken from the code (the red dot sits on the crosshair in a Latch2 sights shot).
- 2026-12-11: swimming in the sea (dive, breath, drowning, swim pose; Swim 15/15) and background people can
  be shot and looted (NpcKill 14/14, loot rows by LOOT in f9ec050).
- 2026-12-12: FOB Bravo placeholder boxes replaced by real buildings (Tools/lo_fob.py): a walk-in armory
  bunker, a two-storey command post behind the Duty terminal and three open vehicle hangars.
- 2026-12-12: walled safe area on the west island (wall, two gates, North Plaza casino and quartermaster;
  Tools/lo_safe.py); Black Perch no longer built; four intake tattoo patches.
- 2026-12-12: safe-area systems: gate actor, supply / Cash Stash / unlock terminals replace Rook, Black Perch
  retired from State and travel, intake tattoo worn as a patch (Safe 56/56, Gear 50/50, Shift 27/27).
- 2026-12-12: tests moved to the new FOB safe zone and Gate City: nearest-station lookups, Routes for the new
  streets, Downtown retired, NPC bodies reroll empty pockets. Full suite green, unit tests 22/22.

- 2026-12-12: safe zone cut down to the FOB compound (casino square, gates in the fence, motor pool); the old
  slice block and Road Out replaced by a new city with PD, shops, clinic, yard (Tools/lo_newcity.py).
- 2026-12-12: Bravo Town shop safes back (crime ground again); 349 loot shelves in the new city's 71 walk-in
  buildings (lo_loot_spots.add_city_spots).
