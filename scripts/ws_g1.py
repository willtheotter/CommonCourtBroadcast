#!/usr/bin/env python3
"""Graphic states for the Classic 2024 World Series Game 1, built from data/classics/ws_2024_g1.json only.

    scripts/ws_g1.py bug --first-pitch                       # UpdateBaseballBug before the first pitch
    scripts/ws_g1.py bug --before "Freddie Freeman"          # ...just before the pitch that decides his plate
                                                             #    appearance (count, outs, runners, score then)
    scripts/ws_g1.py bug --after "Giancarlo Stanton" --inning 6   # ...right after it
    scripts/ws_g1.py bug --final                             # ...final
    scripts/ws_g1.py events                                  # lists every event, numbered

A player is a full name or a unique part of one; --inning N picks among his plate appearances (the last one
if there are several and no --inning). Team names are the data's codes mapped by data/onair_codes.json
(NYA -> NYY, LAN -> LAD). Stripe colours are left empty (neutral): the data has none. Every state carries Tag
"REPLAY".

After the third out the bug shows the next half inning (0 outs, nobody on, 0-0): it never shows 3 outs. The
final shows Status "FINAL", or "FINAL/10" for extra innings (the innings played, from the data).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "ws_2024_g1.json")
CODES = os.path.join(HERE, "..", "data", "onair_codes.json")
BALL = set("BIPV")
STRIKE = set("CASMQKTOL")
FOUL = set("FR")


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def on_air(code):
    with open(CODES, encoding="utf-8") as f:
        return json.load(f)["retrosheet"].get(code, code)


def count_after(pitches):
    """(balls, strikes) after the last pitch listed (each pitch carries the count before it)."""
    if not pitches:
        return 0, 0
    p = pitches[-1]
    b, s = p["balls"], p["strikes"]
    if p["code"] in BALL:
        b += 1
    elif p["code"] in STRIKE or (p["code"] in FOUL and s < 2):
        s += 1
    return min(b, 3), min(s, 2)


def state(t, inning, half, outs, bases, away, home, balls=0, strikes=0, status=""):
    return {
        "AwayName": on_air(t["away"]), "AwayRuns": str(away), "AwayColor": "",
        "HomeName": on_air(t["home"]), "HomeRuns": str(home), "HomeColor": "",
        "Inning": 0 if status else inning, "Half": "" if status else half, "Status": status,
        "Outs": 0 if status else outs, "Balls": 0 if status else balls, "Strikes": 0 if status else strikes,
        "bOnFirst": bool(bases[0]) and not status, "bOnSecond": bool(bases[1]) and not status,
        "bOnThird": bool(bases[2]) and not status, "Tag": "REPLAY",
    }


def final_status(t):
    n = max(p["inning"] for p in t["plays"])
    return "FINAL" if n == 9 else f"FINAL/{n}"


def bug_before(t, i, pitch=None):
    """Before pitch number `pitch` (1-based) of event i, or before its last pitch."""
    p = t["plays"][i]
    ps = p["pitches"]
    k = len(ps) if pitch is None else pitch
    b, s = (ps[k - 1]["balls"], ps[k - 1]["strikes"]) if ps and k >= 1 else (0, 0)
    return state(t, p["inning"], p["half"], p["outs_before"], p["bases_before"], p["away_before"], p["home_before"], b, s)


def bug_after(t, i):
    """Right after event i: the next half inning after a third out, the final after the last event."""
    plays = t["plays"]
    p = plays[i]
    if i == len(plays) - 1:
        return state(t, 0, "", 0, [None] * 3, p["away_after"], p["home_after"], status=final_status(t))
    if p["outs_after"] == 3:
        n = plays[i + 1]
        return state(t, n["inning"], n["half"], 0, [None] * 3, p["away_after"], p["home_after"])
    b, s = (0, 0) if p["pa_end"] else count_after(p["pitches"])
    return state(t, p["inning"], p["half"], p["outs_after"], p["bases_after"], p["away_after"], p["home_after"], b, s)


def find(t, who, inning=None):
    """Index of the plate appearance (deciding event) of that player, in that inning if given."""
    names = t["players"]
    ids = [pid for pid, n in names.items() if who.lower() in n.lower()]
    if len({names[x] for x in ids}) != 1:
        sys.exit(f"{who!r} matches {sorted({names[x] for x in ids}) or 'nobody'}; give a full name")
    hits = [i for i, p in enumerate(t["plays"]) if p["pa_end"] and p["batter"] in ids
            and (inning is None or p["inning"] == inning)]
    if not hits:
        sys.exit(f"No plate appearance by {names[ids[0]]}" + (f" in inning {inning}" if inning else ""))
    return hits[-1]


def main():
    a = sys.argv[1:]
    t = load()
    if a[:1] == ["events"]:
        for i, p in enumerate(t["plays"]):
            print(f"{i:3d} {p['half'][:3]} {p['inning']:2d}  {p['outs_before']} out  {t['players'][p['batter']]:<22} {p['event']}")
        return
    if len(a) < 2 or a[0] != "bug":
        sys.exit(__doc__)
    inning = int(a[a.index("--inning") + 1]) if "--inning" in a else None
    if a[1] == "--first-pitch":
        s = bug_before(t, 0, pitch=1)
    elif a[1] == "--final":
        s = bug_after(t, len(t["plays"]) - 1)
    elif a[1] in ("--before", "--after") and len(a) >= 3:
        i = find(t, a[2], inning)
        s = bug_before(t, i) if a[1] == "--before" else bug_after(t, i)
    else:
        sys.exit(__doc__)
    print(json.dumps(s))


if __name__ == "__main__":
    main()
