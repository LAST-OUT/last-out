# LAST OUT art upgrade plan (draft, 2026-12-04)

Goal: realistic, gritty military look. Less blocky, real surfaces, believable light and sound.
Owner said go on 2026-12-04. Each phase ends with before/after pictures and a sneak peek.

## Status

- Phase 1 done: weathered master (`Tools/lo_look.py`), military grade (`Tools/lo_lighting.py`).
- Phase 2 mostly done from owned Fab packs (Twinmotion, Tent, Roads); still open: stencil decals, camo net.
- Phase 3 started: sandbags, HESCO, Jersey barrier, drum, crate, tyres remodelled in Blender. Next: container, generator, pallet, chain-link and barbed fences, lamps, street props, house shells.
- Phase 4 and 5 not started. Owned packs to use first: Essential_Foosteps_SK, FreeWeaponSFX, Free_Sounds_Pack (sound); Military, Modern_Insurgent_7, FreeAnimationLibrary, GameAnimsPack (characters).

## Where we are

- 206 meshes, all built in code from bevelled boxes and cylinders (Unreal Geometry Script).
- 70 flat colour materials (Concrete, Rust, Steel, Fabric, Dirt, Green, WarmWood, ...), little or no texture detail.
- 12 audio assets. No real characters or animation set.

## Tools

- **Unreal:** Geometry Script (modelling by script), the material editor (procedural wear and grime), decals, lighting and post-process, PCG for scattering clutter.
- **Blender 5.3** (D:\blender.exe, run headless by script): real modelling (bevel, subdivide, sag, displace), UV unwrapping, baking texture maps (colour, normal, roughness) from procedural shaders, export to FBX.
- **Free scanned assets, CC0 only (free for commercial use, no credit needed):** Poly Haven and ambientCG for textures and HDRIs, plus CC0 sound libraries.
- Every file pulled from the internet is logged in `LAST_OUT_ASSET_SOURCES.md` (what, where from, licence) so we always know what is not ours.

## Phase 1: one master material, lighting and post (all Unreal, no downloads)

- One master material that every `MI_LO_*` uses. It has:
  - texture slots;
  - world-aligned (triplanar) projection, so the box-built models need no UVs;
  - procedural edge wear, grime in corners and at the base of walls, dust on top faces, colour variation so no two walls match;
  - wetness and dirt controls.
- Lighting: Lumen tuned for outdoors, sun and sky to match, height fog, ambient occlusion, contact shadows.
- Post-process: a muted military colour grade, slight film grain, vignette and exposure set per map.
- Result: the whole game changes at once with no new models yet.

## Phase 2: texture library (Poly Haven / ambientCG scans plus Blender bakes)

About 20 PBR sets at 2K (colour, normal, roughness, AO), mapped onto the 70 materials:

| Set | Covers | Source |
|---|---|---|
| Cast concrete, stained | Concrete, Ruin, Plaster, Pavement | scan |
| Asphalt, cracked; road paint | Asphalt, Paint | scan |
| Dry dirt, gravel, desert sand, beach | Dirt, Sand, Beach, Cliff | scan |
| Painted steel (olive, chipped) | Green, Steel, B_* boxes | Blender bake |
| Rusted corrugated sheet | Rust, Roof | scan + bake |
| Shipping container paint | FreightOchre, FreightTeal | Blender bake |
| Canvas and sandbag weave | Fabric, Cloth* | Blender bake |
| Plywood, worn planks | Wood, WarmWood | scan |
| Brick, rough | Brick | scan |
| Camo net, foliage | Leaf, PalmLeaf, Grass, Bark | scan + bake |
| Rubber, tyre; glass, dirty | Rubber, Glass, ShopGlass | bake |
| Car paint with dust | Car*, Real_Sport* | material only |

Stencils and markings (unit numbers, NO ENTRY, arrows, hazard stripes) are made by us in Blender and used as decals.

## Phase 3: less blocky models

- Upgrade our model helper: rounded bevels, subdivision, noise sag and dents, proper UVs. Every rebuilt mesh gets them.
- Remodel the hero pieces in Blender or Geometry Script, then re-import:
  - sandbags, HESCO baskets, Jersey barriers, concrete T-walls;
  - shipping containers, ammo crates, pallets;
  - Quonset hut (T2) and bunker (T3) houses, the T1 tent;
  - fences and gates, the depot, street props, the vehicles.
- Decals: oil stains, cracks, tyre marks, graffiti, bullet holes, leaks.
- PCG clutter: litter, rubble, cables, weeds along walls.

## Phase 4: sound

- Ambience per district (wind, distant traffic, generators, gulls in the bay, radio chatter at the posts).
- Footsteps per surface; doors, locks, the drill; vehicles; UI clicks; weapons with distance tails.
- Sources: CC0 libraries. Freesound needs a login (the owner's). Sonniss GDC bundles are free and royalty-free.

## Phase 5: characters (needs the owner)

- Scripting good human characters and animation from scratch is the weakest spot.
- Best route: a free character and animation pack from Fab, or Mixamo. Both need the owner's sign-in. I then retarget, dress them in our military gear and hook them up.

## What I need from the owner

- Approve each download batch. I show the list (file names, source, size), you say yes, I download and log it.
- Sign-ins only if we use Fab, Mixamo or Freesound.
- Look calls at each checkpoint: grit level, colour grade, how worn.

## Order

1 → 2 → 3 run back to back: about one session each for 1 and 2; 3 is ongoing, hero pieces first. 4 can run alongside. 5 when you are ready to sign in.
