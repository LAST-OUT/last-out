#!/usr/bin/env python3
"""Apply the LAST OUT GitHub setup (AGENTS.md, rules 1-4 and 8). Safe to rerun.

  python Tools/setup_github.py --repo ORG/REPO

Needs gh signed in as an organization owner (scopes: repo, workflow, admin:org, project).
Does: repo settings (merge commits only, never auto-delete branches, default branch test), the three shared
branches, teams devs / live / test with repo access, the three rulesets, impact and "in progress" labels,
GitHub milestones mirrored from project/milestones, and the "LAST OUT" Project board.
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADMIN_ROLE = 5  # built-in RepositoryRole id for "admin"
TEAMS = {  # name: (repo permission, may merge into production/main without a second approval, description)
    "devs": ("push", True, "LAST OUT developers"),
    "live": ("maintain", True, "Live servers and releases (production)"),
    "test": ("triage", False, "Testers: play test builds, file and rate issues"),
}
LABELS = {
    "impact: high": ("b60205", "Breaks play, crashes or a security problem"),
    "impact: medium": ("fbca04", "Affects some players or features"),
    "impact: low": ("0e8a16", "Cosmetic or nice-to-have"),
    "in progress": ("1d76db", "Claimed: see the comment for who, what and which branch"),
}


def gh(*args, body=None, ok_codes=()):
    cmd = ["gh", *args]
    if body is not None:
        cmd += ["--input", "-"]
    r = subprocess.run(cmd, input=json.dumps(body) if body is not None else None, capture_output=True, text=True,
                       encoding="utf-8")
    if r.returncode and not any(c in (r.stdout + r.stderr) for c in ok_codes):
        sys.exit(f"Failed: {' '.join(cmd)}\n{r.stdout}{r.stderr}")
    try:
        return json.loads(r.stdout) if r.stdout.strip() else None
    except json.JSONDecodeError:
        return r.stdout


def api(method, path, body=None, ok_codes=()):
    return gh("api", "-X", method, "-H", "Accept: application/vnd.github+json", path, body=body, ok_codes=ok_codes)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="ORG/REPO")
    a = ap.parse_args()
    org, repo = a.repo.split("/")
    R = f"repos/{org}/{repo}"

    # Repo settings: merge commits only, keep head branches, issues and projects on.
    api("PATCH", R, {"allow_merge_commit": True, "allow_squash_merge": False, "allow_rebase_merge": False,
                     "allow_auto_merge": False, "delete_branch_on_merge": False, "has_issues": True,
                     "has_projects": True, "merge_commit_title": "PR_TITLE", "merge_commit_message": "PR_BODY"})
    print("settings: merge commits only, auto-delete head branches off")

    # Shared branches from the default branch's tip, then make test the default.
    branches = {b["name"] for b in api("GET", f"{R}/branches?per_page=100")}
    tip = api("GET", f"{R}/commits/HEAD")["sha"]
    for b in ("test", "production", "main"):
        if b not in branches:
            api("POST", f"{R}/git/refs", {"ref": f"refs/heads/{b}", "sha": tip})
    api("PATCH", R, {"default_branch": "test"})
    print("branches: test (default), production, main")

    # Teams and their access.
    team_ids = {}
    for name, (perm, _, desc) in TEAMS.items():
        t = api("GET", f"orgs/{org}/teams/{name}", ok_codes=("404",))
        if not t or "id" not in t:
            t = api("POST", f"orgs/{org}/teams", {"name": name, "description": desc, "privacy": "closed"})
        team_ids[name] = t["id"]
        api("PUT", f"orgs/{org}/teams/{name}/repos/{org}/{repo}", {"permission": perm})
    print("teams: " + ", ".join(f"{n} ({TEAMS[n][0]})" for n in TEAMS))

    # Rulesets.
    bypass = [{"actor_id": ADMIN_ROLE, "actor_type": "RepositoryRole", "bypass_mode": "pull_request"}] + \
        [{"actor_id": team_ids[n], "actor_type": "Team", "bypass_mode": "pull_request"}
         for n, (_, no_approval, _) in TEAMS.items() if no_approval]
    pr = lambda n, owners: {"type": "pull_request", "parameters": {
        "required_approving_review_count": n, "dismiss_stale_reviews_on_push": False,
        "require_code_owner_review": owners, "require_last_push_approval": owners,
        "required_review_thread_resolution": False, "allowed_merge_methods": ["merge"]}}
    rulesets = [
        {"name": "Keep every branch", "target": "branch", "enforcement": "active", "bypass_actors": [],
         "conditions": {"ref_name": {"include": ["~ALL"], "exclude": []}},
         "rules": [{"type": "deletion"}]},
        {"name": "Protect test", "target": "branch", "enforcement": "active", "bypass_actors": [],
         "conditions": {"ref_name": {"include": ["refs/heads/test"], "exclude": []}},
         "rules": [{"type": "deletion"}, {"type": "non_fast_forward"}, pr(0, False)]},
        {"name": "Protect main and production", "target": "branch", "enforcement": "active",
         "bypass_actors": bypass,
         "conditions": {"ref_name": {"include": ["refs/heads/main", "refs/heads/production"], "exclude": []}},
         "rules": [{"type": "deletion"}, {"type": "non_fast_forward"}, pr(1, True),
                   {"type": "required_status_checks", "parameters": {
                       "strict_required_status_checks_policy": False, "do_not_enforce_on_create": False,
                       "required_status_checks": [{"context": "commit-messages"}, {"context": "checks"}]}}]},
    ]
    existing = {r["name"]: r["id"] for r in api("GET", f"{R}/rulesets") or []}
    for rs in rulesets:
        if rs["name"] in existing:
            api("PUT", f"{R}/rulesets/{existing[rs['name']]}", rs)
        else:
            api("POST", f"{R}/rulesets", rs)
        print(f"ruleset: {rs['name']}")

    # Labels.
    for name, (color, desc) in LABELS.items():
        api("POST", f"{R}/labels", {"name": name, "color": color, "description": desc}, ok_codes=("already_exists",))
    print("labels: " + ", ".join(LABELS))

    # Milestones mirrored from project/milestones/M<n>-name.md.
    have = {m["title"] for m in api("GET", f"{R}/milestones?state=all&per_page=100")}
    for path in sorted(glob.glob(os.path.join(ROOT, "project", "milestones", "M*.md"))):
        text = open(path, encoding="utf-8").read()
        title = text.splitlines()[0].lstrip("# ").strip()
        goal = re.search(r"## Goal\s+(.+?)\n\n", text, re.S)
        if title not in have:
            api("POST", f"{R}/milestones", {"title": title, "description":
                f"{goal.group(1).strip() if goal else ''} Plan: project/milestones/{os.path.basename(path)}"})
    print("milestones: mirrored from project/milestones")

    # Project board, linked to the repo.
    projects = gh("project", "list", "--owner", org, "--format", "json") or {}
    number = next((p["number"] for p in projects.get("projects", []) if p["title"] == "LAST OUT"), None)
    if number is None:
        number = gh("project", "create", "--owner", org, "--title", "LAST OUT", "--format", "json")["number"]
    gh("project", "link", str(number), "--owner", org, "--repo", f"{org}/{repo}", ok_codes=("already",))
    print(f"project board: LAST OUT (#{number})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
