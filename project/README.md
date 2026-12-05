# LAST OUT

A multiplayer heist-and-territory game built in Unreal Engine 5.8: plan robberies in the city of Ashford Reach,
launder the money through your house in the Outskirts, hold territory, and get out before BLUEFOR catches you.

## How it is built

| Area | Where |
|---|---|
| Game code (C++) | `Source/LAST_OUT` (Game, Player, World, Net, Profile, UI, Test) |
| Persistent State service, matchmaking, instances | `Source/LAST_OUT/Net` |
| Map and art build scripts (Unreal Python, Blender) | `Tools/` |
| Our own source art (Blender exports, textures) | `SourceArt/` |
| Design notes | `LAST_OUT_*.md` at the repo root |
| Rules for people and AI agents | `AGENTS.md` |

Maps: `L_FrontEnd`, `L_Opening` (intake), `L_BlackPerch` (start hub), `L_RavensGate_Slice` (Ashford Reach city),
`L_Outskirts` (plots and territory).

## What is not in this repository

The repository is public, so `Content/` is not in Git: most of it is third-party store packs (Fab / Marketplace /
Megascans / Character Creator) whose licences don't allow sharing the raw files, and our own `Content/LastOut`
stays out until every asset in it has had its licence checked (some are built from pack or template assets).
To open the maps, install the packs listed in `LAST_OUT_NOT_OURS.md` and get `Content/LastOut` from the owner.

## Running it locally

- Build the editor target `LAST_OUTEditor` (Development, Win64) from `LAST_OUT.uproject`.
- `Tools/PlayLocal.ps1` starts a local State and servers; `Tools/RunMultiplayerTest.ps1` runs the test suite.
- Once per clone: `powershell -ExecutionPolicy Bypass -File Tools\install_hooks.ps1`.

## Milestones

| Id | Milestone | File |
|---|---|---|
| M1 | Dedicated servers | `milestones/M1-dedicated-servers.md` |
| M2 | Art and content match | `milestones/M2-art-and-content.md` |
| M3 | UI and icons | `milestones/M3-ui-and-icons.md` |
| M4 | Performance | `milestones/M4-performance.md` |
| M5 | Release | `milestones/M5-release.md` |