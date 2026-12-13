#!/usr/bin/env python3
"""Check the processed 2024 World Series Game 1 timeline against the ground truth, from that file alone.

    scripts/verify_ws_g1.py            # prints each check, then PASS or FAIL (exit 0 / 1)

Ground truth: Dodgers 6, Yankees 3 in 10 innings, ending on Freddie Freeman's walk-off grand slam off Nestor
Cortes, on the first pitch, with two outs in the bottom of the 10th. The runs by inning are printed from the
data (not checked against anything: there's no outside source for them here). Pitch speed and the slam's
distance aren't in Retrosheet's data, and are reported as such, never filled in.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "ws_2024_g1.json")

TRUTH = {
    "final": {"LAN": 6, "NYA": 3},
    "innings": 10,
    "slam": {"batter": "Freddie Freeman", "pitcher": "Nestor Cortes", "inning": 10, "half": "bottom",
             "outs": 2, "pitch": 1, "runs": 4},
}


def load(path=TIMELINE):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def line_score(t):
    """Runs by inning for each side, from the score after each event."""
    runs = {"top": {}, "bottom": {}}
    for p in t["plays"]:
        side = "away" if p["half"] == "top" else "home"
        r = p[f"{side}_after"] - p[f"{side}_before"]
        runs[p["half"]][p["inning"]] = runs[p["half"]].get(p["inning"], 0) + r
    last = max(p["inning"] for p in t["plays"])
    return ([runs["top"].get(i, 0) for i in range(1, last + 1)],
            [runs["bottom"].get(i, 0 if i < last else "X") for i in range(1, last + 1)])


def checks(t):
    """Yields (description, expected, got)."""
    plays, names = t["plays"], t["players"]
    last = plays[-1]
    yield "World Series game 1 (series_game), Dodger Stadium (LOS03)", (1, "LOS03"), (t.get("series_game"), t["site"])
    yield "final LAD (LAN in the data)", TRUTH["final"]["LAN"], last["home_after"]
    yield "final NYY (NYA in the data)", TRUTH["final"]["NYA"], last["away_after"]
    yield "innings", TRUTH["innings"], max(p["inning"] for p in plays)
    away, home = line_score(t)
    yield "runs by inning add up to the final", [3, 6], [sum(away), sum(x for x in home if x != "X")]
    s = TRUTH["slam"]
    yield "last play is a home run", "HR", last["kind"]
    yield "  ...by", s["batter"], names[last["batter"]]
    yield "  ...off", s["pitcher"], names[last["pitcher"]]
    yield "  ...inning", (s["inning"], s["half"]), (last["inning"], last["half"])
    yield "  ...outs", s["outs"], last["outs_before"]
    yield "  ...bases loaded", True, all(last["bases_before"])
    yield "  ...on pitch number", s["pitch"], len(last["pitches"])
    yield "  ...count before it", "0-0", f"{last['pitches'][0]['balls']}-{last['pitches'][0]['strikes']}"
    yield "  ...runs on it (a grand slam)", s["runs"], len(last["scored"])
    yield "  ...walk-off: LAD behind before, ahead after", True, \
        last["home_before"] < last["away_before"] and last["home_after"] > last["away_after"]


def main():
    t = load()
    fails = 0
    for what, want, got in checks(t):
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    away, home = line_score(t)
    print(f"  info {t['away']} by inning: {' '.join(map(str, away))}")
    print(f"  info {t['home']} by inning: {' '.join(map(str, home))}")
    b = t["plays"][-1]["batted"]
    print(f"  info the slam as the data has it: trajectory {b['trajectory']}, zone {b['location']}"
          f"{', hit hard' if b['contact'] == 'hard' else ''}")
    print(f"  info not in the data, so not shown or checked: {t['source']['not_in_source']}")
    print("PASS" if not fails else f"FAIL: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
