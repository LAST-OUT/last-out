#!/usr/bin/env python3
"""Build and publish a LAST OUT release the same way every time (AGENTS.md, rule 6).

  python Tools/publish_release.py test     [--no-build] [--dry-run] [--engine D:\\UE_5.8]
  python Tools/publish_release.py stable   [--no-build] [--dry-run] [--engine D:\\UE_5.8]

  test   : built from branch "test",       tag test-vYYYY.MM.DD.NNN, GitHub pre-release
  stable : built from branch "production", tag vYYYY.MM.DD.NNN,      GitHub release
Never builds from main. NNN is that day's release count for the channel, starting at 001.
Release notes list the pull requests merged since the channel's previous release.

Needs a clean checkout of the branch, up to date with origin, plus git, gh (signed in) and, unless --no-build,
the Unreal Engine install (RunUAT) to package the Win64 game.
"""
import argparse
import datetime
import os
import re
import shutil
import subprocess
import sys

CHANNELS = {"test": ("test", "test-v", True), "stable": ("production", "v", False)}
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MERGE = re.compile(r"^Merge pull request #(\d+) from (\S+)")


def next_version(tags, day, prefix):
    """day is 'YYYY.MM.DD'; returns the next 'YYYY.MM.DD.NNN' for this channel prefix."""
    rx = re.compile(r"^" + re.escape(prefix) + re.escape(day) + r"\.(\d{3})$")
    n = max([int(m.group(1)) for t in tags for m in [rx.match(t)] if m] + [0])
    return f"{day}.{n + 1:03d}"


def run(*cmd, capture=True, check=True):
    r = subprocess.run(cmd, cwd=ROOT, capture_output=capture, text=True, encoding="utf-8")
    if check and r.returncode:
        sys.exit(f"Failed: {' '.join(cmd)}\n{(r.stdout or '')}{(r.stderr or '')}")
    return (r.stdout or "").strip()


def previous_tag(prefix):
    tags = [t for t in run("git", "tag", "--list", prefix + "*", "--sort=-v:refname").splitlines()
            if re.match(re.escape(prefix) + r"\d{4}\.\d{2}\.\d{2}\.\d{3}$", t)]
    return tags[0] if tags else None


def release_notes(prev, branch):
    rng = f"{prev}..HEAD" if prev else "HEAD"
    lines = []
    for block in run("git", "log", rng, "--first-parent", "--merges", "--format=%s%n%b%x00").split("\0"):
        block = block.strip()
        m = MERGE.match(block)
        if m:
            title = block.splitlines()[1].strip() if len(block.splitlines()) > 1 else ""
            lines.append(f"- #{m.group(1)} {title} (from {m.group(2)})")
    head = f"Changes since {prev}" if prev else "First release"
    return f"## {head}\n\nBuilt from `{branch}` at {run('git', 'rev-parse', '--short', 'HEAD')}.\n\n" + \
        ("\n".join(lines) if lines else "- No pull requests merged since the last release.") + "\n"


def build(engine, version):
    uat = os.path.join(engine, "Engine", "Build", "BatchFiles", "RunUAT.bat")
    if not os.path.isfile(uat):
        sys.exit(f"RunUAT not found at {uat}; pass --engine or use --no-build")
    out = os.path.join(ROOT, "Packaged", version)
    project = os.path.join(ROOT, "LAST_OUT.uproject")
    r = subprocess.run([uat, "BuildCookRun", f"-project={project}", "-platform=Win64", "-clientconfig=Shipping",
                        "-build", "-cook", "-stage", "-pak", "-archive", f"-archivedirectory={out}", "-unattended",
                        "-utf8output"], cwd=ROOT)
    if r.returncode:
        sys.exit("Packaging failed; nothing was tagged or published.")
    return shutil.make_archive(os.path.join(ROOT, "Packaged", f"LAST_OUT-{version}-Win64"), "zip", out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("channel", choices=sorted(CHANNELS))
    ap.add_argument("--no-build", action="store_true", help="tag and publish notes without packaging the game")
    ap.add_argument("--dry-run", action="store_true", help="print what would happen; change nothing")
    ap.add_argument("--engine", default=os.environ.get("UE_ROOT", r"D:\UE_5.8"))
    a = ap.parse_args()
    branch, prefix, pre = CHANNELS[a.channel]

    run("git", "fetch", "origin", "--tags")
    current = run("git", "rev-parse", "--abbrev-ref", "HEAD")
    if current == "main":
        sys.exit("Never build from main.")
    if current != branch:
        sys.exit(f"A {a.channel} release is built from '{branch}'; check it out first (now on '{current}').")
    if run("git", "status", "--porcelain"):
        sys.exit("The working tree has changes; a release is built from a clean checkout.")
    if run("git", "rev-parse", "HEAD") != run("git", "rev-parse", f"origin/{branch}"):
        sys.exit(f"Local '{branch}' differs from origin/{branch}; pull first.")

    day = datetime.date.today().strftime("%Y.%m.%d")
    version = next_version(run("git", "tag", "--list").splitlines(), day, prefix)
    tag = prefix + version
    prev = previous_tag(prefix)
    notes = release_notes(prev, branch)
    print(f"Release {tag} from {branch} ({'pre-release' if pre else 'release'})\n\n{notes}")
    if a.dry_run:
        return 0

    asset = None if a.no_build else build(a.engine, version)
    notes_file = os.path.join(ROOT, "Saved", f"release-notes-{tag}.md")
    os.makedirs(os.path.dirname(notes_file), exist_ok=True)
    with open(notes_file, "w", encoding="utf-8") as f:
        f.write(notes)
    run("git", "tag", "-a", tag, "-m", f"LAST OUT {tag}")
    run("git", "push", "origin", tag)
    cmd = ["gh", "release", "create", tag, "--title", f"LAST OUT {tag}", "--notes-file", notes_file,
           "--target", branch]
    if pre:
        cmd.append("--prerelease")
    else:
        cmd.append("--latest")
    if asset:
        cmd.append(asset)
    print(run(*cmd))
    return 0


if __name__ == "__main__":
    sys.exit(main())
