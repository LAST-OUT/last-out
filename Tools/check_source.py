#!/usr/bin/env python3
"""Source checks run by CI (AGENTS.md, rules 7, 9 and 10).

  python Tools/check_source.py                  secrets / addresses / big-file checks and Python syntax
  python Tools/check_source.py --no-test-only   also fail while any "TEST-ONLY" marker remains
                                                (CI adds this for pull requests into production or main)

Debug or measurement code is marked with a comment starting "TEST-ONLY" so it can be found and removed before
a release.
"""
import ipaddress
import os
import re
import subprocess
import sys

ROOT = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip() or "."
TEXT_EXT = {".py", ".ps1", ".cpp", ".h", ".cs", ".ini", ".md", ".yml", ".yaml", ".json", ".uproject", ".txt", ".sh", ""}
MARKER = re.compile(r"(//|#|/\*|<!--|;)\s*TEST-ONLY")
SECRETS = [
    (re.compile(r"https://(?:discord|discordapp)\.com/api/webhooks/\d+/"), "Discord webhook URL"),
    (re.compile(r"\bgh[pousr]_[A-Za-z0-9]{30,}"), "GitHub token"),
    (re.compile(r"\bAKIA[0-9A-Z]{16}\b"), "AWS access key"),
    (re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----"), "private key"),
    (re.compile(r"\bsk-[A-Za-z0-9_-]{20,}"), "API secret key"),
    (re.compile(r"(?i)\b(password|passwd|api[_-]?key|secret|token)\s*[=:]\s*['\"][^'\"\s]{6,}['\"]"), "hard-coded secret"),
]
IPV4 = re.compile(r"(?<![\w.])(?:\d{1,3}\.){3}\d{1,3}(?![\w.])")  # not part of a dotted version id
MAX_NON_LFS = 5 * 1024 * 1024
SELF = {"Tools/check_source.py"}


def tracked():
    out = subprocess.run(["git", "ls-files", "-z"], cwd=ROOT, capture_output=True, text=True, encoding="utf-8").stdout
    return [p for p in out.split("\0") if p]


def lfs_files():
    out = subprocess.run(["git", "lfs", "ls-files", "-n"], cwd=ROOT, capture_output=True, text=True).stdout
    return set(out.split())


def allowed_ip(s):
    try:
        ip = ipaddress.ip_address(s)
    except ValueError:
        return True  # version numbers such as 1.2.3.4 that are not addresses
    return ip.is_loopback or ip.is_unspecified or str(ip).startswith("0.")


def main(argv):
    check_markers = "--no-test-only" in argv
    errors, markers = [], []
    lfs = lfs_files()
    for rel in tracked():
        path = os.path.join(ROOT, rel)
        if not os.path.isfile(path):
            continue
        if os.path.getsize(path) > MAX_NON_LFS and rel not in lfs:
            errors.append(f"{rel}: over 5 MB and not in Git LFS (add its type to .gitattributes)")
        if os.path.splitext(rel)[1].lower() not in TEXT_EXT or rel in SELF:
            continue
        try:
            text = open(path, encoding="utf-8-sig").read()
        except (UnicodeDecodeError, OSError):
            continue
        for n, line in enumerate(text.splitlines(), 1):
            for rx, what in SECRETS:
                if rx.search(line):
                    errors.append(f"{rel}:{n}: looks like a {what}; secrets never go in the repo")
            for m in IPV4.finditer(line):
                if not allowed_ip(m.group(0)):
                    errors.append(f"{rel}:{n}: IP address {m.group(0)}; server addresses never go in the repo")
            if MARKER.search(line):
                markers.append(f"{rel}:{n}: {line.strip()[:100]}")
        if rel.endswith(".py"):
            try:
                compile(text, rel, "exec")
            except SyntaxError as e:
                errors.append(f"{rel}:{e.lineno}: Python syntax error: {e.msg}")
    if markers:
        print(f"{len(markers)} TEST-ONLY marker(s):")
        for m in markers:
            print("  " + m)
        if check_markers:
            errors.append("TEST-ONLY code must be removed before merging into production or main")
    for e in errors:
        print("ERROR " + e)
    if errors:
        return 1
    print("Source checks pass.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
