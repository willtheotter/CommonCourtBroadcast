#!/usr/bin/env python3
"""Check the processed Super Bowl LI timeline against the ground truth, from that file alone.

    scripts/verify_sb51.py            # prints each check, then PASS or FAIL (exit 0 / 1)

Official-stat rules: a pass attempt is a pass play or a spike that isn't a sack, a two-point try or a play wiped
out by a penalty ("no_play" in the source). Passing yards count completions only. Touchdowns don't include
two-point tries. A two-point conversion counts when the source marks it a success.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "super_bowl_51.json")

TRUTH = {
    "final": {"NE": 34, "ATL": 28},
    "overtime": True,
    "deficit": {"NE": 3, "ATL": 28, "qtr": 3, "clock_after": "08:31"},   # ATL led 28-3 with 8:31 left in the 3rd
    "unanswered": 31,                                                      # NE scored the final 31 points
    "qb": {
        "Tom Brady": {"cmp": 43, "att": 62, "yds": 466, "td": 2, "int": 1},
        "Matt Ryan": {"cmp": 17, "att": 23, "yds": 284, "td": 2, "int": 0},
    },
    "white": {"rec": 14, "rec_yds": 110, "td": 3, "ot_td_yards": 2},
    "tie": {"receiver": "Danny Amendola", "qtr": 4, "clock_after": "00:57", "score": 28},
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


def white_line(plays, who="James White"):
    rec = [p["pass"] for p in plays if p.get("pass") and p["pass"]["receiver"] == who and p["pass"]["complete"] and not p["pass"]["two_point"]]
    rush = [p["rush"] for p in plays if p.get("rush") and p["rush"]["rusher"] == who and not p["rush"]["two_point"]]
    tds = [p["td"] | {"qtr": p["qtr"]} for p in plays if "td" in p and p["td"]["player"] == who]
    return {"rec": len(rec), "rec_yds": sum(x["yards"] for x in rec), "rec_td": sum(x["touchdown"] for x in rec),
            "rush": len(rush), "rush_yds": sum(x["yards"] for x in rush), "rush_td": sum(x["touchdown"] for x in rush), "tds": tds}


def deficit_index(plays):
    """The play after which ATL led 28-3 (the extra point after Coleman's touchdown)."""
    d = TRUTH["deficit"]
    return next(i for i, p in enumerate(plays) if p["away_score"] == d["NE"] and p["home_score"] == d["ATL"])


def tie_index(plays):
    t = TRUTH["tie"]
    return next(i for i, p in enumerate(plays) if p.get("pass") and p["pass"]["two_point"] and p["pass"]["two_point_good"]
                and p["pass"]["receiver"] == t["receiver"])


def checks(t):
    """Yields (description, expected, got)."""
    plays = t["plays"]
    last = plays[-1]
    yield "game", ("2016_21_NE_ATL", "NE", "ATL", "2017-02-05", "NRG Stadium"), (t["game_id"], t["away"], t["home"], t["date"], t["venue"])
    yield "final NE", TRUTH["final"]["NE"], last["away_score"]
    yield "final ATL", TRUTH["final"]["ATL"], last["home_score"]
    yield "decided in overtime (last play in OT, tied after regulation)", True, last["qtr"] == 5 and \
        [p for p in plays if p["qtr"] == 4][-1]["away_score"] == [p for p in plays if p["qtr"] == 4][-1]["home_score"]
    i = deficit_index(plays)
    d = TRUTH["deficit"]
    yield "ATL led 28-3: in the 3rd, with 8:31 left", (d["qtr"], d["clock_after"]), (plays[i]["qtr"], plays[i]["clock_after"])
    yield "NE scored the final 31 points (and ATL none)", (TRUTH["unanswered"], 0), (last["away_score"] - d["NE"], last["home_score"] - d["ATL"])
    for qb, want in TRUTH["qb"].items():
        got = qb_line(plays, qb)
        for k, v in want.items():
            yield f"{qb} {k.upper()}", v, got[k]
    w = white_line(plays)
    yield "James White catches", TRUTH["white"]["rec"], w["rec"]
    yield "James White receiving yards", TRUTH["white"]["rec_yds"], w["rec_yds"]
    yield "James White touchdowns", TRUTH["white"]["td"], len(w["tds"])
    ot = [x for x in w["tds"] if x["qtr"] == 5]
    yield "James White's OT touchdown: a 2-yard run", [("rush", TRUTH["white"]["ot_td_yards"])], [(x["kind"], x["yards"]) for x in ot]
    real = [p for p in plays if p.get("type")]
    yield "the OT touchdown was the game's last play", True, "td" in real[-1] and real[-1]["td"]["player"] == "James White"
    k = tie_index(plays)
    tt = TRUTH["tie"]
    yield "Amendola's 2-pt catch tied it 28-28 with 0:57 left in the 4th", (tt["qtr"], tt["clock_after"], tt["score"], tt["score"]), \
        (plays[k]["qtr"], plays[k]["clock_after"], plays[k]["away_score"], plays[k]["home_score"])
    f = t.get("facts", {})
    yield "facts: Wikipedia revision pinned", True, "oldid=" in f.get("source", {}).get("url", "")
    yield "facts: first Super Bowl decided in overtime (quoted)", True, "first Super Bowl to be decided in overtime" in f.get("first_overtime", "")
    yield "facts: 28-3 with 8:31 left (quoted, matches the data)", True, "28–3 lead with 8:31 left" in f.get("lead_28_3", "")
    yield "facts: Ryan's line (quoted, matches the data)", True, "17 of 23 passes for 284 yards" in f.get("ryan_line", "")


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
