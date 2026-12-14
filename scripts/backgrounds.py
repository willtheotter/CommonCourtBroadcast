#!/usr/bin/env python3
"""The background clip behind each Classic (data/backgrounds.json: Wikimedia Commons, venue or city only; aerial
video, or a push across an aerial photo where no usable video exists) and its on-air credit, "Video: <author>,
Wikimedia Commons, <licence>" ("Photo: ..." for a clip made from a photo). scripts/build_backgrounds.py builds the
clips.

    scripts/backgrounds.py args g7|kobe|rams|sb51|ws|nlcs|daytona   # CCCameraRig SetBackground parameters (JSON)
    scripts/backgrounds.py credit <classic>                          # the on-air credit line alone
    scripts/backgrounds.py credits                                   # two lines for the end slate: every clip credited
    scripts/backgrounds.py check                                     # licence, files, checksums, brightness; exits 1 on a problem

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

# Each Classic's clip: video of its venue or city where Commons has a usable one, else its aerial photo, pushed.
CLASSIC = {"g7": "oracle", "kobe": "la_b", "rams": "la_a", "sb51": "houston", "ws": "dodger",
           "nlcs": "dodger", "daytona": "daytona"}
LICENCE = re.compile(r"^(Public domain|CC0 1\.0|CC BY(-SA)? [1-4]\.0)$")
MAX_CREDIT = 72   # CC Backdrop refuses longer credits (they are never cut)


def load():
    with open(JSON, encoding="utf-8") as f:
        return json.load(f)["backgrounds"]


def credit(entry):
    licence = entry["licence"]
    shown = "public domain" if licence == "Public domain" else licence
    kind = "Video" if entry.get("kind") == "video" else "Photo"
    return f"{kind}: {entry['author']}, Wikimedia Commons, {shown}"


def entry_for(classic):
    if classic not in CLASSIC:
        raise SystemExit(f"unknown Classic {classic!r} (one of {', '.join(CLASSIC)})")
    return load()[CLASSIC[classic]]


def credit_lines():
    """The end slate's background credits, two lines: each author once, with their licence and how many clips."""
    data = load()
    by = {}
    for key in dict.fromkeys(CLASSIC.values()):
        e = data[key]
        lic = "public domain" if e["licence"] == "Public domain" else e["licence"]
        by.setdefault((e["author"], lic, e.get("kind", "photo")), []).append(key)
    parts = [f"{author} ({'video' if kind == 'video' else 'photo'}{', ' + str(len(keys)) + ' clips' if len(keys) > 1 else ''}), {lic}"
             for (author, lic, kind), keys in by.items()]
    half = (len(parts) + 1) // 2
    return ["Backgrounds, Wikimedia Commons — " + "; ".join(parts[:half]) + ";", "; ".join(parts[half:])]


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
    files = [(e["file"], e.get("sha256"))] + ([(e["source_file"], e.get("source_sha256"))] if e.get("kind") == "photo" else [])
    for f, want in files:
        path = os.path.join(ROOT, f)
        if not os.path.isfile(path):
            out.append(f"{f} is missing")
        else:
            digest = hashlib.sha256(open(path, "rb").read()).hexdigest()
            if digest != want:
                out.append(f"{f} checksum {digest[:12]} != {str(want)[:12]} in the JSON")
    if not re.fullmatch(r"[A-Za-z0-9_.-]+\.mp4", os.path.basename(e["file"])):
        out.append("clip file name isn't a plain .mp4 name")
    if e.get("kind") not in ("video", "photo"):
        out.append("kind is neither video nor photo")
    if e.get("kind") == "video" and not (isinstance(e.get("seconds"), list) and len(e["seconds"]) == 2 and e["seconds"][0] < e["seconds"][1]):
        out.append("no seconds [from, to] for the video")
    luma = e.get("luma") or {}
    if not luma or luma.get("mean_max", 999) > 70 or luma.get("max", 999) > 140 or luma.get("mean_min", 0) < 5:
        out.append(f"brightness {luma} outside mean 5-70 / brightest 140 (scripts/build_backgrounds.py measures it)")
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
