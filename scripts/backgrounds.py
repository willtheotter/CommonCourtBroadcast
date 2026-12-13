#!/usr/bin/env python3
"""The background photo behind each Classic (data/backgrounds.json: Wikimedia Commons, venue or city only) and its
on-air credit, "Photo: <author>, Wikimedia Commons, <licence>".

    scripts/backgrounds.py args g7|kobe|rams|sb51|ws|nlcs|daytona   # CCCameraRig SetBackground parameters (JSON)
    scripts/backgrounds.py credit <classic>                          # the on-air credit line alone
    scripts/backgrounds.py credits                                   # two lines for the end slate: every photo credited
    scripts/backgrounds.py check                                     # licence, file, checksum, size; exits 1 on a problem

Only public domain, CC0, CC BY and CC BY-SA files are allowed (never NC or ND); a file whose licence isn't one of
those, whose checksum doesn't match, or that is missing fails the check and is never used.
"""
import hashlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
JSON = os.path.join(ROOT, "data", "backgrounds.json")

# Each Classic's photo: its venue, or its city where the venue's free photos show league branding.
CLASSIC = {"g7": "oracle", "kobe": "staples", "rams": "coliseum", "sb51": "houston", "ws": "dodger",
           "nlcs": "dodger", "daytona": "daytona"}
LICENCE = re.compile(r"^(Public domain|CC0 1\.0|CC BY(-SA)? [1-4]\.0)$")
MAX_CREDIT = 72   # CC Backdrop refuses longer credits (they are never cut)


def load():
    with open(JSON, encoding="utf-8") as f:
        return json.load(f)["backgrounds"]


def credit(entry):
    licence = entry["licence"]
    shown = "public domain" if licence == "Public domain" else licence
    return f"Photo: {entry['author']}, Wikimedia Commons, {shown}"


def entry_for(classic):
    if classic not in CLASSIC:
        raise SystemExit(f"unknown Classic {classic!r} (one of {', '.join(CLASSIC)})")
    return load()[CLASSIC[classic]]


def credit_lines():
    """The end slate's photo credits, two lines: each author once, with their licence and how many photos."""
    data = load()
    by = {}
    for key in dict.fromkeys(CLASSIC.values()):
        e = data[key]
        lic = "public domain" if e["licence"] == "Public domain" else e["licence"]
        by.setdefault((e["author"], lic), []).append(key)
    parts = [f"{author}, {lic}" + (f" ({len(keys)} photos)" if len(keys) > 1 else "") for (author, lic), keys in by.items()]
    half = len(parts) // 2
    return ["Background photos, Wikimedia Commons — " + "; ".join(parts[:half]) + ";", "; ".join(parts[half:])]


def problems(key, e):
    out = []
    if not LICENCE.match(e.get("licence", "")):
        out.append(f"licence {e.get('licence')!r} is not public domain, CC0, CC BY or CC BY-SA")
    if "NC" in e.get("licence", "") or "ND" in e.get("licence", ""):
        out.append("NC/ND licence")
    if e["licence"] != "Public domain" and not e.get("licence_url", "").startswith("https://creativecommons.org/"):
        out.append("no licence URL")
    for field in ("commons_page", "author", "revision"):
        if not e.get(field):
            out.append(f"no {field}")
    if not str(e.get("commons_page", "")).startswith("https://commons.wikimedia.org/wiki/File:"):
        out.append("not a Wikimedia Commons file page")
    path = os.path.join(ROOT, e["file"])
    if not os.path.isfile(path):
        out.append(f"{e['file']} is missing")
    else:
        digest = hashlib.sha256(open(path, "rb").read()).hexdigest()
        if digest != e.get("sha256"):
            out.append(f"{e['file']} checksum {digest[:12]} != {str(e.get('sha256'))[:12]} in the JSON")
    if not re.fullmatch(r"[A-Za-z0-9_.-]+\.(jpg|png)", os.path.basename(e["file"])):
        out.append("file name isn't plain")
    if len(credit(e)) > MAX_CREDIT:
        out.append(f"credit is {len(credit(e))} characters (max {MAX_CREDIT})")
    return out


def main():
    a = sys.argv[1:]
    if a[:1] == ["args"] and len(a) == 2:
        e = entry_for(a[1])
        bad = problems(CLASSIC[a[1]], e)
        if bad:
            raise SystemExit(f"{CLASSIC[a[1]]}: " + "; ".join(bad))
        print(json.dumps({"File": os.path.basename(e["file"]), "Credit": credit(e)}, ensure_ascii=False))
    elif a[:1] == ["credit"] and len(a) == 2:
        print(credit(entry_for(a[1])))
    elif a == ["credits"]:
        print("\n".join(credit_lines()))
    elif a == ["check"]:
        bad = 0
        data = load()
        for key, e in data.items():
            p = problems(key, e)
            bad += bool(p)
            print(("ok   " if not p else "FAIL ") + f"{key}: {credit(e)} ({e['commons_title']}, rev {e['revision']})"
                  + ("" if not p else " — " + "; ".join(p)))
        for classic, key in CLASSIC.items():
            if key not in data:
                bad += 1
                print(f"FAIL {classic}: no {key} in data/backgrounds.json")
        print("PASS" if not bad else f"FAILED: {bad}")
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
