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
