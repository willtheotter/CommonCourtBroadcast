#!/usr/bin/env python3
"""Check the processed 2025 NLCS Game 4 timeline against the ground truth, from that file alone.

    scripts/verify_nlcs_g4.py          # prints each check, then PASS or FAIL (exit 0 / 1)

Ground truth: Dodgers 5, Brewers 1. Shohei Ohtani: three solo home runs (1st, 4th, 7th), 3-for-3 with a walk,
3 RBI, 3 runs; pitching, 10 strikeouts and no runs. Innings, settled from the data: 6.0 (18 outs); he also
faced two batters in the 7th (a walk and a single) without getting an out, which is why some accounts say
"six-plus". The sweep, the pennant, NLCS MVP and "first pitcher in history" aren't in a single game's events:
they're quoted from Wikipedia at fixed revisions in the timeline's facts block, and checked as quotes.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "nlcs_2025_g4.json")
OHTANI = "ohtas001"

TRUTH = {
    "final": {"LAN": 5, "MIL": 1},
    "innings": 9,
    "batting": {"ab": 3, "h": 3, "hr": 3, "bb": 1, "rbi": 3, "r": 3, "hr_innings": [1, 4, 7], "hr_runs": [1, 1, 1]},
    "pitching": {"outs": 18, "ip": "6.0", "k": 10, "r": 0, "h": 2, "bb": 3, "batters_in_7th_no_out": 2},
}
NOT_AT_BAT = ("W", "IW", "HP", "CI")


def load(path=TIMELINE):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def batting(t, pid=OHTANI):
    pas = [p for p in t["plays"] if p["pa_end"] and p["batter"] == pid]
    sac = lambda p: any(m in ("SF", "SH") for m in p["event"].split(".")[0].split("/")[1:])  # noqa: E731
    hrs = [p for p in pas if p["kind"] == "HR"]
    rbi = sum(len(p["scored"]) for p in pas if p["kind"] != "E" and "GDP" not in p["event"])
    return {"ab": sum(1 for p in pas if p["kind"] not in NOT_AT_BAT and not sac(p)), "h": sum(1 for p in pas if p["hit"]),
            "hr": len(hrs), "bb": sum(1 for p in pas if p["kind"] in ("W", "IW")), "rbi": rbi,
            "r": sum(p["scored"].count(pid) for p in t["plays"]),
            "hr_innings": [p["inning"] for p in hrs], "hr_runs": [len(p["scored"]) for p in hrs]}


def pitching(t, pid=OHTANI):
    """Outs, strikeouts, hits, walks, and runs charged: runs scored while he pitched, plus runners he left on
    base who scored later."""
    plays = t["plays"]
    his = [i for i, p in enumerate(plays) if p["pitcher"] == pid]
    last = his[-1]
    left_on = {r for r in plays[last]["bases_after"] if r}
    half = (plays[last]["inning"], plays[last]["half"])
    later = [p for p in plays[last + 1:] if (p["inning"], p["half"]) == half]
    runs = sum(len(plays[i]["scored"]) for i in his) + sum(1 for p in later for r in p["scored"] if r in left_on)
    outs = sum(plays[i]["outs_after"] - plays[i]["outs_before"] for i in his)
    pas = [plays[i] for i in his if plays[i]["pa_end"]]
    last_inning = [p for p in pas if p["inning"] == plays[last]["inning"]]
    return {"outs": outs, "ip": f"{outs // 3}.{outs % 3}", "k": sum(1 for p in pas if p["kind"] == "K"), "r": runs,
            "h": sum(1 for p in pas if p["hit"]), "bb": sum(1 for p in pas if p["kind"] in ("W", "IW")),
            "batters_in_7th_no_out": len(last_inning) if plays[last]["inning"] == 7 and
            all(p["outs_after"] == p["outs_before"] for p in last_inning) else 0,
            "last_index": last, "strikeouts": [i for i in his if plays[i]["pa_end"] and plays[i]["kind"] == "K"]}


def checks(t):
    """Yields (description, expected, got)."""
    plays, last = t["plays"], t["plays"][-1]
    yield "game", ("LAN202510170", "2025/10/17", "MIL", "LAN", "LOS03"), (t["game"], t["date"], t["away"], t["home"], t["site"])
    yield "NLCS game 4 (series_game)", 4, t.get("series_game")
    yield "final LAD (LAN in the data)", TRUTH["final"]["LAN"], last["home_after"]
    yield "final MIL", TRUTH["final"]["MIL"], last["away_after"]
    yield "innings", TRUTH["innings"], max(p["inning"] for p in plays)
    b = batting(t)
    for k, v in TRUTH["batting"].items():
        yield f"Ohtani batting {k.upper()}", v, b[k]
    p = pitching(t)
    for k, v in TRUTH["pitching"].items():
        yield f"Ohtani pitching {k.upper()}", v, p[k]
    f = t.get("facts", {})
    for key, must in (("sweep", "four-game sweep"), ("mvp", "won the NLCS MVP"), ("first", "first pitcher in history")):
        yield f"facts: {key} (quoted from a pinned revision)", True, must in f.get(key, {}).get("quote", "") and \
            "oldid=" in f.get(key, {}).get("url", "")


def main():
    t = load()
    fails = 0
    for what, want, got in checks(t):
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    hrs = [p for p in t["plays"] if p["pa_end"] and p["batter"] == OHTANI and p["kind"] == "HR"]
    for p in hrs:
        print(f"  info HR in the {p['inning']}: trajectory {p['batted']['trajectory']}, zone {p['batted']['location']}, "
              f"pitches {''.join(x['code'] for x in p['pitches'])}")
    print(f"  info not in the data, so not shown or checked: {t['source']['not_in_source']}")
    print("PASS" if not fails else f"FAIL: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
