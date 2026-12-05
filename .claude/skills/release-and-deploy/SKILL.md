---
name: release-and-deploy
description: LAST OUT release, promotion, archive, rollback and server deploy steps. Use before tagging or publishing a test or stable release, promoting test to production or production to main, deploying a build to a test or production server, rolling back, or deciding whether debug or measurement code may ship.
---

# Release and deploy (LAST OUT)

The rules live in `AGENTS.md` (sections 2, 6, 6b, 6c and 9). This skill only lists the steps in order. If the two
ever disagree, `AGENTS.md` wins: fix this file.

## Before anything

1. Read `AGENTS.md`. Run `git status`. Work only through pull requests; never push to `test`, `production` or
   `main`, never force-push, reset or delete a branch.
2. Know which environment you are touching. Test servers and test builds run `test`. Production servers and
   stable builds run `production`. `main` runs nowhere.

## Promote a change

1. `dev/<login>` -> `test` by PR (merge commit). Deploy that `test` build to a test server and try it there.
2. Only once it has been tried on a test server: `test` -> `production` by PR. Someone other than the author
   approves, unless they are in the owner, `devs` or `live` groups. Batch promotions; go early only for a
   critical fix.
3. After a stable release is running in production: `production` -> `main` by PR. Never merge anything else
   into `main`.
4. Before a PR into `production` or `main`, search for `TEST-ONLY` markers; CI fails while any remain. Debug or
   measurement code belongs on a dev branch or a local build, not on `test` or `production`.

## Make a release

1. Clean checkout of the branch (`test` for a test release, `production` for a stable one), up to date with
   origin.
2. `python Tools/publish_release.py test` or `python Tools/publish_release.py stable`. Try `--dry-run` first.
   Versions are `YYYY.MM.DD.NNN`; tags `test-v...` (pre-release) and `v...` (release).
3. The release must carry its kits: the game client or installer and the dedicated server package, test kits
   on a test release, stable kits on a stable one.
4. The notes get one section per platform ("Install on Windows", "Install on Linux") with the exact command in
   a code block. The script writes them; do not type them by hand.
5. Afterwards there must be exactly one current test release and one current stable release published.

## Deploy to a server

1. `git fetch origin`. Pin the release SHA (from the release tag).
2. Check the SHA is reachable from the right branch:
   `git merge-base --is-ancestor <sha> origin/test` for a test server,
   `git merge-base --is-ancestor <sha> origin/production` for a production server. Stop if it is not.
3. Build from a clean checkout of that SHA. Record the SHA and the SHA-256 of every package before deploying.
4. Approval: a test server deploy may be self-approved. A production deploy needs a second admin's OK first.
   An AI agent asks the owner and waits for their own yes in chat.
5. Deploy. Then check the server reports ready and runs the expected version.
6. Record the result (SHA, package hashes, version seen, ready or not) on the related issue. A commit or a push
   is not a deploy: leave the issue open until the fix is live and verified.

## Roll back

Redeploy an earlier tagged release with the deploy steps above. Never reset, revert-by-force or force-push a
branch to roll back.

## Gaps to know about

`Tools/publish_release.py` does not yet attach the server package, write the per-platform install sections or
record the SHA and package hashes. Until it does, say so in the release PR or issue rather than doing those
steps by hand without a record.
