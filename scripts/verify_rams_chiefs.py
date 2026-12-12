#!/usr/bin/env python3
"""Check the processed Rams 54, Chiefs 51 timeline against the ground truth, from that file alone.

    scripts/verify_rams_chiefs.py            # prints each check, then PASS or FAIL (exit 0 / 1)

Official-stat rules: a pass attempt is a pass play that isn't a sack, a two-point try or a play wiped out
by a penalty (those are "no_play" in the source). Passing yards count completions only. Touchdowns
include returns, not two-point tries.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "rams_chiefs_2018.json")

TRUTH = {
    "final": {"LA": 54, "KC": 51},
    "quarters": {"KC": [7, 16, 7, 21], "LA": [13, 10, 17, 14]},
    "qb": {
        "Patrick Mahomes": {"cmp": 33, "att": 46, "yds": 478, "td": 6, "int": 3},
        "Jared Goff": {"cmp": 31, "att": 49, "yds": 413, "td": 4, "int": None},
    },
    "goff_rush_td": 1,
    "go_ahead": {"passer": "Jared Goff", "player": "Gerald Everett", "yards": 40, "qtr": 4, "clock_after": "01:49"},
    "touchdowns": 14,
    "ebukam": {"player": "Samson Ebukam", "kinds": ["fumble return", "interception return"], "team": "LA"},
}


def load(path=TIMELINE):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def attempts(plays, passer):
    return [p["pass"] for p in plays if "pass" in p and p["pass"]["passer"] == passer
            and not p["pass"]["sack"] and not p["pass"]["two_point"]]


def qb_line(plays, passer):
    a = attempts(plays, passer)
    return {"cmp": sum(x["complete"] for x in a), "att": len(a), "yds": sum(x["yards"] for x in a if x["complete"]),
            "td": sum(x["touchdown"] for x in a), "int": sum(x["interception"] for x in a)}


def quarter_points(plays, team, side):
    ends = {}
    for p in plays:
        ends[p["qtr"]] = p[f"{side}_score"]
    out, prev = [], 0
    for q in sorted(ends):
        out.append(ends[q] - prev)
        prev = ends[q]
    return out


def checks(t):
    """Yields (description, expected, got)."""
    plays = t["plays"]
    last = plays[-1]
    yield "final LAR (LA in the data)", TRUTH["final"]["LA"], last["home_score"]
    yield "final KC", TRUTH["final"]["KC"], last["away_score"]
    yield "KC by quarter", TRUTH["quarters"]["KC"], quarter_points(plays, "KC", "away")
    yield "LAR by quarter", TRUTH["quarters"]["LA"], quarter_points(plays, "LA", "home")
    for qb, want in TRUTH["qb"].items():
        got = qb_line(plays, qb)
        for k, v in want.items():
            if v is not None:
                yield f"{qb} {k.upper()}", v, got[k]
    tds = [p["td"] | {"qtr": p["qtr"], "clock_after": p["clock_after"]} for p in plays if "td" in p]
    yield "Jared Goff rushing TDs", TRUTH["goff_rush_td"], sum(1 for d in tds if d["kind"] == "rush" and d["player"] == "Jared Goff")
    yield "touchdowns, all kinds", TRUTH["touchdowns"], len(tds)
    g = TRUTH["go_ahead"]
    match = [d for d in tds if d["kind"] == "pass" and d.get("passer") == g["passer"] and d["player"] == g["player"] and d["yards"] == g["yards"]]
    yield f"{g['passer']} to {g['player']}, {g['yards']}-yard TD", 1, len(match)
    if match:
        yield "  ...in Q4", g["qtr"], match[0]["qtr"]
        yield "  ...scored with this left (clock after the play)", g["clock_after"], match[0]["clock_after"]
        i = next(i for i, p in enumerate(plays) if "td" in p and p["td"]["player"] == g["player"] and p["td"]["yards"] == g["yards"])
        yield "  ...was the go-ahead score (LAR trailed before, led after)", True, plays[i - 1]["home_score"] < plays[i - 1]["away_score"] and plays[i + 1]["home_score"] > plays[i + 1]["away_score"]
    e = TRUTH["ebukam"]
    yield f"{e['player']} defensive TDs", sorted(e["kinds"]), sorted(d["kind"] for d in tds if d["player"] == e["player"] and d["team"] == e["team"])


def main():
    t = load()
    fails = 0
    for what, want, got in checks(t):
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    print("PASS" if not fails else f"FAIL: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
