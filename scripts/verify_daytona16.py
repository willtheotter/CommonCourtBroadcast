#!/usr/bin/env python3
"""Check data/classics/daytona500_2016.json against the ground truth of the Classic 2016 Daytona 500.

    python3 -I scripts/verify_daytona16.py

Ground truth (the race as reported): Denny Hamlin beat Martin Truex Jr. by 0.010 s, the closest finish in the
race's history; Kyle Busch 3rd, Kevin Harvick 4th; Hamlin led 95 of 200 laps. Also from the article: 20 lead
changes among 15 drivers, 6 cautions for 31 laps, Hamlin leading the last lap.

Gaps behind second (Busch +0.102, Harvick +0.147) are not in the source, so they are listed as not checked and
never shown. Prints each check and PASS or FAIL (exit 0 / 1).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "daytona500_2016.json")

TRUTH = {
    "top4": [("Denny Hamlin", "11"), ("Martin Truex Jr.", "78"), ("Kyle Busch", "18"), ("Kevin Harvick", "4")],
    "margin": "0.010",
    "laps": 200,
    "winner_led": 95,
    "lead_changes": 20,
    "different_leaders": 15,
    "cautions": 6,
    "caution_laps": 31,
    "not_in_source": {"Kyle Busch gap to the winner": "+0.102", "Kevin Harvick gap to the winner": "+0.147"},
}


def load(path=TIMELINE):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def leader(t, lap):
    return next(r["driver"] for r in t["leader_runs"] if r["first"] <= lap <= r["last"])


def checks(t):
    """Yields (description, expected, got)."""
    f = t["finishers"]
    for i, (name, car) in enumerate(TRUTH["top4"]):
        yield f"P{i + 1}", f"{name} #{car}", f"{f[i]['driver']} #{f[i]['car']}"
    yield "winning margin (as written, never rounded)", TRUTH["margin"], t["margin_seconds"]
    yield "race distance", TRUTH["laps"], t["distance_laps"]
    yield "top 4 on the lead lap", [TRUTH["laps"]] * 4, [r["laps"] for r in f[:4]]
    yield "laps led by the winner", TRUTH["winner_led"], f[0]["laps_led"]
    yield "most laps led", f[0]["driver"], max(f, key=lambda r: r["laps_led"])["driver"]
    yield "laps led add up to the distance", TRUTH["laps"], sum(r["laps_led"] for r in f)
    yield "lead changes", TRUTH["lead_changes"], len(t["leader_runs"]) - 1
    yield "  ...among different drivers", TRUTH["different_leaders"], len({r["driver"] for r in t["leader_runs"]})
    yield "cautions", (TRUTH["cautions"], TRUTH["caution_laps"]), (t["cautions"], t["caution_laps"])
    yield "leader on the last lap", f[0]["driver"], leader(t, TRUTH["laps"])
    yield "credit line present", True, bool(t["source"]["credit"])


def main():
    t = load()
    fails = 0
    for what, want, got in checks(t):
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    lapped = [f"{r['driver']} +{t['distance_laps'] - r['laps']}" for r in t["finishers"] if r["laps"] < t["distance_laps"]]
    print(f"  info laps down (laps completed; why a car stopped isn't in the source): {', '.join(lapped)}")
    print(f"  info leader of lap 199: {leader(t, 199)}")
    for what, value in TRUTH["not_in_source"].items():
        print(f"  not checked, not in the source: {what} ({value})")
    print(f"  info not in the data, so not shown: {t['source']['not_in_source']}")
    print("PASS" if not fails else f"FAIL: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
