# LAST OUT: what is not ours

The owner asked for a running list of everything in the game that someone else made, so we know what to replace with
original work before release. Nothing here comes from ROB RUN: its files on the F: drive were only listed, never opened,
copied or unpacked. ROB RUN's *ideas* (how a session flows, money laundering, banks) come from the owner's own
screenshots and notes in `LAST_OUT_ROBRUN_REFERENCE.md`; LAST OUT's versions are written from scratch with our own
names, numbers and art.

Store packs (Fab / Unreal Marketplace) are normally licensed for use in shipped games, so they are allowed to ship.
They are listed so we know which parts of the look are not unique to LAST OUT. Check each pack's licence on Fab before
release.

Last checked 2026-12-03. "Used" means the game's code, build scripts or config load it directly; maps and materials may
still use other packs indirectly.

## Used by the game now

| What | Where | Used for | Replace with our own? |
|---|---|---|---|
| UE mannequin and template animations | `/Game/Characters` | Bodies, idle, run, jump | Yes, before release: own animation set |
| Template rifle and pistol | `/Game/Weapons` | Held weapons | Yes: own weapon models |
| Realistic male body | `/Game/QuantumCharacter` | Realistic male player body | Optional (licensed pack) |
| Footstep sounds | `/Game/Essential_Foosteps_SK` | Steps | Optional |
| Weapon sounds | `/Game/FreeWeaponSFX`, `/Game/Free_Sounds_Pack` | Shots, suppressed shots | Optional; own suppressed sounds would make it more distinct |
| Pistol model | `/Game/MW_Pistol_SK` | Sidearm | Optional |
| Muzzle flash | `/Game/NW_MuzzleFX` | Muzzle flash | Optional |
| Clear glass | `/Game/AdvancedGlassPack` | Downtown windows | Optional |
| Road meshes | `/Game/SM_Roads_05` | Roads | Optional |
| One surface material | `/Game/TwinmotionMaterials` | A ground material | Optional |
| Vehicle parts | `/Game/Vehicles` | Vehicle art | Optional |

## Installed but not used by the code (owner imports)

AAB_BasicShadersPack, AdvancedRealisticGlass, Attaku, BloodDecals, CamouflagePattern, CraftedWood_Material,
CT_Components, DeadBodies_Poses_nikoff, FirstPersonRifleAnimations, FPS_Weapon_Bundle, FreeAnimationLibrary,
FreeSurfaceDecals5Pack, GameAnimsPack, IrisPro, MaterialsLeather, Materials_Frabric, Military, Modern_Insurgent_7,
muzzle_flash, MWLandscapeAutoMaterial, NeonGrid, NiagaraExamples, Pack_Bonus, StampIt, SubstrateMaterials,
Tent_Material_Pack, UniversalHealthSystem, UnrealDrive_CitySample, Vefects, VehicleVarietyPack, WaterMaterials,
ZombiSkinMaterial. Together these are about 25 GB. Unused packs can be left out of the packaged game (they are not
cooked unless something references them).

## Ours (made for LAST OUT)

Everything under `/Game/LastOut` (meshes made by `Tools/lo_*.py`, materials, maps, data), the UI pictures and icons in
`Content/Slate/LastOut`, and all C++ in `Source/LAST_OUT`.

## Licence check of Content/LastOut for the public repo (2026-12-05)

Each asset was checked for data copied in from elsewhere (its imports, and the build script that made it).
A material or map that only *points at* a pack asset holds none of the pack's data, so it can be shared; it just
needs the pack installed to look right.

| Result | What | Files |
|---|---|---|
| In the repo: our own | Audio (made by `lo_sounds.py`), Blueprints, Data, Maps, our materials and material instances, Blender models and baked textures, generated surface textures, models built by our scripts (props, gear, armour, hair, weapons other than the Corvid rifles) | about 580 |
| Kept out: third-party | `Characters/Female` (Character Creator 4 export: body, textures, materials), `Characters/Quantum` (copies of QuantumCharacter pack materials), `Materials/Cars/M_LO_*Body` (copies of VehicleVarietyPack materials) | 49 |
| Kept out: Epic template | `SKM_LO_Male`/`SKM_LO_Female` (template mannequins), car meshes, `SM_LO_Wreck`, `SM_LO_Runner`, wheels and `SM_LO_Corvid1-3` (template cars and rifle), `SM_LO_Head*`/`SM_LO_Collar*` (MetaHuman template head) | 20 |

Epic template and MetaHuman content is licensed for use in Unreal projects and shipped games, but publishing the raw
assets in a public repository is not clearly allowed, so it stays out. `SourceArt/` (Blender models and generated
textures) is all our own.