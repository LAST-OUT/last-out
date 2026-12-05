#!/usr/bin/env python3
"""Check LAST OUT commit messages (AGENTS.md, rule 5).

Used two ways, with the same rules:
  python Tools/check_commit_message.py <message-file>      (the commit-msg hook, .githooks/commit-msg)
  python Tools/check_commit_message.py --range BASE..HEAD   (CI: every commit a push or PR adds)

Rules:
  - subject of 72 characters or fewer, not a placeholder such as "wip";
  - a blank line after the subject, then optionally one to three short lines (72 characters or fewer);
  - a trailer "Milestone: M<number>" or "Milestone: none" in the last paragraph;
  - issues are referenced with "Refs #N", never "Fixes", "Closes" or "Resolves".
Merge commits (two parents, or a subject starting "Merge ") are made by Git or GitHub and are skipped.
"""
import re
import subprocess
import sys

MAX_SUBJECT = 72
MAX_BODY_LINES = 3
MAX_BODY_LINE = 72
PLACEHOLDERS = {
    "wip", "fix", "fixes", "fixed", "update", "updates", "updated", "changes", "change", "stuff", "misc", "temp",
    "tmp", "test", "testing", "asdf", "commit", "save", "work", "todo", "minor", "edit", "edits", "x", ".", "-", "...",
}
MILESTONE = re.compile(r"^Milestone: (M[1-9][0-9]*|none)$")
TRAILER = re.compile(r"^[A-Za-z][A-Za-z0-9-]*: \S")
CLOSING = re.compile(r"\b(fix(es|ed)?|close[sd]?|resolve[sd]?)\s+#\d+", re.IGNORECASE)


def problems(message):
    lines = [l.rstrip() for l in message.replace("\r\n", "\n").split("\n") if not l.startswith("#")]
    while lines and not lines[-1]:
        lines.pop()
    if not lines or not lines[0].strip():
        return ["the message is empty"]
    subject = lines[0]
    if subject.startswith("Merge "):
        return []
    out = []
    if len(subject) > MAX_SUBJECT:
        out.append(f"subject is {len(subject)} characters; keep it to {MAX_SUBJECT} or fewer")
    if subject.strip().lower().rstrip(".!") in PLACEHOLDERS or re.match(r"^(wip|tmp|temp)\b", subject.strip(), re.I):
        out.append(f'subject "{subject}" is a placeholder; say what the change does')
    if len(lines) < 2 or lines[1] != "":
        out.append("put a blank line after the subject")
    # Split the rest into paragraphs; the last one must be the trailer block.
    paragraphs, cur = [], []
    for l in lines[2:] if len(lines) > 1 and lines[1] == "" else lines[1:]:
        if l == "":
            if cur:
                paragraphs.append(cur)
                cur = []
        else:
            cur.append(l)
    if cur:
        paragraphs.append(cur)
    if not paragraphs or not all(TRAILER.match(l) for l in paragraphs[-1]):
        out.append('end with a trailer paragraph containing "Milestone: M<number>" or "Milestone: none"')
        trailers, body = [], [l for p in paragraphs for l in p]
    else:
        trailers, body = paragraphs[-1], [l for p in paragraphs[:-1] for l in p]
        ms = [l for l in trailers if l.startswith("Milestone:")]
        if len(ms) != 1 or not MILESTONE.match(ms[0]):
            out.append('the trailer needs exactly one "Milestone: M<number>" or "Milestone: none"')
    if len(body) > MAX_BODY_LINES:
        out.append(f"the body has {len(body)} lines; keep it to {MAX_BODY_LINES} short lines or fewer")
    for l in body:
        if len(l) > MAX_BODY_LINE:
            out.append(f"body line is over {MAX_BODY_LINE} characters: {l[:40]}...")
    if CLOSING.search(message):
        out.append('reference issues with "Refs #N", never "Fixes", "Closes" or "Resolves"')
    return out


def git(*args):
    return subprocess.run(["git", *args], check=True, capture_output=True, text=True, encoding="utf-8").stdout


def check_range(revs):
    failed = 0
    for sha in git("rev-list", "--no-merges", *revs).split():
        msg = git("log", "-1", "--format=%B", sha)
        p = problems(msg)
        if p:
            failed += 1
            print(f"{sha[:10]} {msg.splitlines()[0] if msg.strip() else ''}")
            for x in p:
                print(f"    - {x}")
    return failed


def main(argv):
    if len(argv) >= 3 and argv[1] == "--range":
        failed = check_range(argv[2:])  # e.g. BASE..HEAD, or HEAD --not refs/remotes/origin/x ...
        if failed:
            print(f"\n{failed} commit message(s) break the rules in AGENTS.md (rule 5).")
            return 1
        print("All commit messages pass.")
        return 0
    if len(argv) == 2:
        with open(argv[1], encoding="utf-8") as f:
            p = problems(f.read())
        if p:
            print("Commit refused (AGENTS.md, rule 5):")
            for x in p:
                print(f"  - {x}")
            print("\nExample:\n  Add bed and lamp to the house room\n\n  Teal bedding to match the reference.\n\n  Milestone: M2")
            return 1
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
