"""LAST OUT: icon audit. Lists every icon name the C++ asks for and checks it against the icons Tools/MakeUiArt.ps1 draws.

Reports:
  missing  - names used in code that MakeUiArt.ps1 does not draw (they show nothing in game);
  unused   - icons drawn but never used;
  uses     - every icon with the places that use it (to spot one icon meaning two things).
Run: python Tools/check_icons.py [--uses]      Exit code 1 when an icon is missing.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "Source", "LAST_OUT")
ART = os.path.join(ROOT, "Tools", "MakeUiArt.ps1")

# Calls whose arguments carry an icon name, and which argument (0-based; -1 = last string literal).
CALLS = {"Icon": 0, "Chip": 0, "Say": 0, "Set": 0, "MenuRow": 1, "Card": 2, "SlantButton": -1, "Word": -1,
         "Badge": -1, "Blip": -1, "Row": -1, "Tab": -1, "Entry": -1}
LITERAL = re.compile(r'(?:TEXT\(|FName\()?\s*"([A-Za-z0-9_]*)"\s*\)?')
LOCTEXT = re.compile(r'NS?LOCTEXT\((?:[^()"]|"(?:[^"\\]|\\.)*")*\)')


def drawn():
    with open(ART, encoding="utf-8-sig") as f:
        return set(re.findall(r"^Icon '([A-Za-z0-9]+)'", f.read(), re.M))


def split_args(text, start):
    """Arguments of the call whose '(' is at text[start]; returns (args, end)."""
    depth, args, cur, i, quote = 0, [], [], start, False
    while i < len(text):
        c = text[i]
        if quote:
            cur.append(c)
            if c == "\\":
                cur.append(text[i + 1])
                i += 1
            elif c == '"':
                quote = False
        elif c == '"':
            quote = True
            cur.append(c)
        elif c in "([{":
            depth += 1
            if depth > 1:
                cur.append(c)
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append("".join(cur).strip())
                return args, i
            cur.append(c)
        elif c == "," and depth == 1:
            args.append("".join(cur).strip())
            cur = []
        else:
            cur.append(c)
        i += 1
    return args, i


def literal(arg):
    m = re.fullmatch(r'(?:TEXT\(|FName\(|FName\(TEXT\()?\s*"([A-Za-z0-9_]+)"\s*\)*', arg.strip())
    return m.group(1) if m else None


def uses():
    found = {}
    for folder, _, files in os.walk(SOURCE):
        for name in files:
            if not name.endswith((".cpp", ".h")):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding="utf-8-sig") as f:
                text = LOCTEXT.sub("LOCTEXT()", f.read())
            rel = os.path.relpath(path, ROOT).replace("\\", "/")

            def add(icon, at):
                line = text.count("\n", 0, at) + 1
                found.setdefault(icon, []).append("{}:{}".format(rel, line))

            for call, index in CALLS.items():
                for m in re.finditer(r"\b{}\s*\(".format(call), text):
                    args, _ = split_args(text, m.end() - 1)
                    lits = [(a, literal(a)) for a in args]
                    if index == -1:
                        pick = next((l for a, l in reversed(lits) if l), None)
                    else:
                        pick = lits[index][1] if index < len(lits) else None
                    if pick:
                        add(pick, m.start())
            # Tables of { ..., LOCTEXT(), "Icon" } (tabs, entries, board rows) and the item map { "ItemId", "Icon" }.
            for m in re.finditer(r"\{[^{}]*LOCTEXT\(\)[^{}]*\}", text):
                lits = re.findall(r'"([A-Z][A-Za-z0-9]+)"', m.group(0))
                if lits:
                    add(lits[-1], m.start())
            if name == "LOStyle.cpp":
                body = text[text.find("FName ItemIcon("):text.find("const FSlateBrush* ItemPicture(")]
                base = text.find("FName ItemIcon(")
                for m in re.finditer(r'\{\s*"[A-Za-z0-9]+"\s*,\s*"([A-Za-z0-9]+)"\s*\}', body):
                    add(m.group(1), base + m.start())
                for m in re.finditer(r'return\s+(?:FName\()?"([A-Za-z0-9]+)"', body):
                    add(m.group(1), base + m.start())
                for m in re.finditer(r'FName\("([A-Za-z0-9]+)"\)', body):
                    add(m.group(1), base + m.start())
    # Icon names set in the item data (IconName): lo_loot.ICONS and lo_arms.GUN_ICONS.
    for name in ("lo_loot.py", "lo_arms.py"):
        path = os.path.join(ROOT, "Tools", name)
        with open(path, encoding="utf-8") as f:
            text = f.read()
        for m in re.finditer(r'^(?:ICONS|GUN_ICONS)\s*=\s*\{(.*?)\}', text, re.M | re.S):
            for icon in re.findall(r':\s*"([A-Za-z0-9]+)"', m.group(1)):
                found.setdefault(icon, []).append("Tools/" + name)
        for icon in re.findall(r'ICONS\["\w+"\]\s*=\s*"([A-Za-z0-9]+)"', text):
            found.setdefault(icon, []).append("Tools/" + name)
    return found


def main():
    have = drawn()
    used = uses()
    missing = sorted(n for n in used if n not in have)
    unused = sorted(have - set(used))
    print("icons drawn: {}, names used: {}".format(len(have), len(used)))
    print("missing ({}): {}".format(len(missing), ", ".join(missing) or "-"))
    for n in missing:
        print("  {}: {}".format(n, ", ".join(used[n][:6])))
    print("unused ({}): {}".format(len(unused), ", ".join(unused) or "-"))
    if "--uses" in sys.argv:
        for n in sorted(used):
            print("{} ({}): {}".format(n, len(used[n]), ", ".join(used[n])))
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
