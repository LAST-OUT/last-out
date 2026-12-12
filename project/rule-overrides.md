# Rule overrides

Every time the owner overrides a rule in `AGENTS.md`, add one line here (newest last). A permanent override
also changes `AGENTS.md` itself. See "These rules stay in force" at the top of `AGENTS.md`.

| Date | Rule (AGENTS.md section) | What the owner said | Scope | Acted on by |
|---|---|---|---|---|
| 2026-12-05 | 1. Branches (one review scope per dev branch) | "Yes, merge it" (PR #8: M2 and M3 work in one PR) | PR #8 only | LAST_OUT_BOSS (merged #8); logged afterwards by GIT_HUB_WORKER |
| 2026-12-05 | 1. Branches (one review scope per dev branch) | "push", then "Yes, do it all" (M2, M3 and no-milestone commits in one PR) | PR #9 only | GIT_HUB_WORKER |
| 2026-12-07 | 1. Branches (one review scope per dev branch) | "Yes, push and PR", then "Push with commands in" (M2 and M3 commits in one PR) | PR #11 only | GIT_HUB_WORKER |
| 2026-12-07 | 9. CI (TEST-ONLY code never goes to test) | "Push with commands in" (play-test console commands Give, GiveMoney, TP, ListItems from 276f4bd go to test) | Until removed; they must come out before any test -> production PR | GIT_HUB_WORKER |
| 2026-12-11 | 1. Branches (one review scope per dev branch) | "ok", then "Yes, push and PR" (M2, M3 and no-milestone commits in one PR) | PR #12 only | GIT_HUB_WORKER |
| 2026-12-12 | 1. Branches (one review scope per dev branch) | "Yes, push and PR" (M2 and M3 commits in one PR) | PR #13 only | GIT_HUB_WORKER |
