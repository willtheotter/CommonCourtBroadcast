#!/usr/bin/env python3
"""Graphic states for the Classic Rams 54, Chiefs 51, built from data/classics/rams_chiefs_2018.json only.

    scripts/rams_chiefs.py bug --kickoff          # UpdateFootballBug parameters before the opening kickoff
    scripts/rams_chiefs.py bug --at 4:01:56       # ...at the snap of the play at Q4 01:56 (score before it)
    scripts/rams_chiefs.py bug --after 4:01:56    # ...right after that play (score after it, clock after it)
    scripts/rams_chiefs.py bug --goal-to-go       # ...at the first snap that's goal to go
    scripts/rams_chiefs.py bug --final            # ...final

Team names are the data's codes mapped to on-air codes by data/onair_codes.json (LA -> LAR; KC stays KC); the
data itself is unchanged. Stripe colours are left empty (neutral), since the data has none. Every state carries Tag "REPLAY": this is a replay of a past game.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "rams_chiefs_2018.json")
CODES = os.path.join(HERE, "..", "data", "onair_codes.json")
QUARTER = {1: "1ST", 2: "2ND", 3: "3RD", 4: "4TH", 5: "OT"}


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def on_air(code, source="nflverse"):
    """The on-air code for a data team code ('LA' -> 'LAR'); unlisted codes pass through."""
    with open(CODES, encoding="utf-8") as f:
        return json.load(f)[source].get(code, code)


def clock_text(mmss):
    """'01:56' -> '1:56' (as a bug shows it)."""
    m, s = mmss.split(":")
    return f"{int(m)}:{s}"


def scrimmage(p):
    """Down, distance, goal to go and possession at this snap, or none for kicks, tries and breaks."""
    if not p.get("down") or p.get("type") in (None, "kickoff", "extra_point"):
        return 0, 0, False, ""
    goal = p.get("yardline_100") is not None and p["ydstogo"] >= p["yardline_100"]
    return p["down"], p["ydstogo"], goal, p["posteam"]


def bug_state(t, i, after=False):
    plays = t["plays"]
    p = plays[i]
    if after:
        score = (p["away_score"], p["home_score"])
        clock = p["clock_after"]
        nxt = plays[i + 1] if i + 1 < len(plays) else None
        down, dist, goal, pos = scrimmage(nxt) if nxt and nxt["qtr"] == p["qtr"] else (0, 0, False, "")
    else:
        prev = plays[i - 1] if i > 0 else None
        score = (prev["away_score"], prev["home_score"]) if prev else (0, 0)
        clock = p["clock"]
        down, dist, goal, pos = scrimmage(p)
    side = "away" if pos == t["away"] else "home" if pos == t["home"] else ""
    return {
        "AwayName": on_air(t["away"]), "AwayScore": str(score[0]), "AwayColor": "",
        "HomeName": on_air(t["home"]), "HomeScore": str(score[1]), "HomeColor": "",
        "Quarter": QUARTER[p["qtr"]], "Clock": clock_text(clock), "Status": "",
        "Down": down, "Distance": dist, "bGoalToGo": goal, "Possession": side, "Tag": "REPLAY",
    }


def find(t, at):
    q, mm, ss = at.split(":")
    for i, p in enumerate(t["plays"]):
        if p["qtr"] == int(q) and p["clock"] == f"{int(mm):02d}:{ss}" and p.get("type") not in (None, "no_play"):
            return i
    sys.exit(f"No play at Q{q} {mm}:{ss}")


def main():
    a = sys.argv[1:]
    if len(a) < 2 or a[0] != "bug":
        sys.exit(__doc__)
    t = load()
    plays = t["plays"]
    if a[1] == "--kickoff":
        s = bug_state(t, 0)
        s.update(Clock="15:00", Down=0, Distance=0, bGoalToGo=False, Possession="")
    elif a[1] == "--at":
        s = bug_state(t, find(t, a[2]))
    elif a[1] == "--after":
        s = bug_state(t, find(t, a[2]), after=True)
    elif a[1] == "--goal-to-go":
        s = bug_state(t, next(i for i, p in enumerate(plays) if scrimmage(p)[2]))
    elif a[1] == "--final":
        s = bug_state(t, len(plays) - 1, after=True)
        s.update(Quarter="", Clock="", Status="FINAL", Down=0, Distance=0, bGoalToGo=False, Possession="")
    else:
        sys.exit(__doc__)
    print(json.dumps(s))


if __name__ == "__main__":
    main()
