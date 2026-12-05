# M5: Release

## Goal

Ship the game on Steam.

## Done when

- [ ] Packaged build made by Tools/publish_release.py
- [ ] Steam depots set up on the owner's account
- [ ] Store page art from in-game pictures
- [ ] Wipe policy written

## Issues

- (none yet)

## Progress log

- 2026-12-05: milestone created with the Git and GitHub setup.
- 2026-12-05: install_hooks sets pull.ff only so pulls never make local merge commits.
- 2026-12-05: release and rollout rules added (AGENTS.md 6, 6b, 6c, 9) with the release-and-deploy skill. Still to
  do in Tools/publish_release.py: attach the server package, write per-platform install sections, record the SHA
  and package hashes.
