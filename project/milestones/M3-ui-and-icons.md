# M3: UI and icons

## Goal

One consistent icon set across inventory, map, roles, actions and status effects.

## Done when

- [ ] Every icon use audited
- [ ] No placeholder icons left

## Issues

- (none yet)

## Progress log

- 2026-12-05: milestone created with the Git and GitHub setup.
- 2026-12-05: main menu and character page rebuilt after the reference: lime accent, dark cell title scene, grey
  studio character page with tabs and tile grids. Front-end auto-walk test passes (title, character, intake).
- 2026-12-05: loot tier list (`project/loot-tiers.md`, made by `Tools/loot_tiers.py`) and icon audit (`Tools/check_icons.py`).
  Owner's loot pass after the reference: guns re-tiered (base common, Mk2 uncommon, Mk3 epic, Ridgeline and the new Breakwater
  LMG legendary), five more gun families, 83 valuables in themed loot lists, 11 new cargo cases with crack recipes, a blue
  Armoury Key, a common vest and a legendary pack. Item tier now sets every card colour; icons come from the item data.
  Built, data tables and 18 gun meshes rebuilt, unit tests 18/18 pass. Key-room placement in a map still to do.
- 2026-12-05: Armoury (blue key) and Store 4 (green key) rooms placed off the north Underworks tunnel; Corvid Mk2 easier to
  find. Map and data rebuilt, checked in running-game pictures, unit tests 18/18.
- 2026-12-05: item pictures for the 83 valuables, 11 cargo cases, new guns, padded vest and expedition pack (small picture
  models in `Tools/lo_items.py`). Unit tests 19/19. Pictures are local only: `Content/Slate` is git-ignored.
- 2026-12-05: pictures for the remaining kit (ammo, plates, keys, fuses, medical, cash, gold, cases; 33 models), so every
  item has one; LOGISTICS supply-line cards and the detail panel now show the item picture. Unit tests 19/19.
- 2026-12-06: street shops (six store pages with own stock, Pawn buys clean goods), interactive map (zoom, drag,
  waypoint), loot window with Take All, Drop, alarm banners and pins, aim/crouch/sights crosshair. Build OK, unit
  tests 21/21, HUD shots checked.
- 2026-12-11: crosshair (hip, aim, sights) and a Bravo Town Gun Store purchase checked in running-game shots; sights
  dot enlarged. Build OK.
- 2026-12-11: breath bar (air squares over the hotbar while diving or recovering). Build OK, shot checked.
- 2026-12-12: safe-area UI (supply terminal page, gate labels, Black Perch off the travel board), intake cutscene
  ending on a tattoo pick sent as ?Tattoo=. Build OK, front-end auto run and map shots checked.
