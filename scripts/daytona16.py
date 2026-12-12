#!/usr/bin/env python3
"""Graphic states for the Classic 2016 Daytona 500, built from data/classics/daytona500_2016.json only.

    scripts/daytona16.py tower --final                 # UpdateLeaderTower: the official finish, page 1 (rows 1-10)
    scripts/daytona16.py tower --final --page 3        # ...page 4 (rows 31-40)
    scripts/daytona16.py tower --lap 57                # ...laps led through lap 57 (the data has only the leader
                                                       #    of each lap, not the running order)
    scripts/daytona16.py finish                        # UpdatePhotoFinish: the top 4, the margin, laps led
    scripts/daytona16.py finish --top 2                # ...only the top 2
    scripts/daytona16.py leaders                       # lists the lap-leader runs

Finish (ORDER): interval LEADER for the winner, the winning margin exactly as the data writes it (0.010) for second,
"+N LAPS" from laps completed, and blank for everyone else: the data has no other gaps.
Laps led (LED): drivers who have led by lap N, most laps first; a tie goes to whoever led first. The leader of lap N
is outlined. Lead changes: leader runs that started by lap N, less one.
Photo finish: the margin exactly as the data writes it; second place's gap is that margin; no gap for 3rd and 4th
(not in the data: the card says so). Laps led from the lap-leader table.
Every state carries Tag "REPLAY" and the data's credit line.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TIMELINE = os.path.join(HERE, "..", "data", "classics", "daytona500_2016.json")
TITLE = "DAYTONA 500"


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def car_of(t, driver):
    return next(r["car"] for r in t["finishers"] if r["driver"] == driver)


def leader(t, lap):
    return next(r["driver"] for r in t["leader_runs"] if r["first"] <= lap <= r["last"])


def lead_changes(t, lap):
    return max(0, sum(1 for r in t["leader_runs"] if r["first"] <= lap) - 1)


def led_through(t, lap):
    """[(driver, laps led by lap)], most first; a tie goes to whoever led first."""
    led, first = {}, {}
    for r in t["leader_runs"]:
        if r["first"] > lap:
            break
        led[r["driver"]] = led.get(r["driver"], 0) + min(r["last"], lap) - r["first"] + 1
        first.setdefault(r["driver"], r["first"])
    return sorted(led.items(), key=lambda kv: (-kv[1], first[kv[0]]))


def tower_led(t, lap):
    rows = [f"{i + 1}|{car_of(t, d)}|{d}|||{n}" for i, (d, n) in enumerate(led_through(t, lap))]
    return {"Mode": "LED", "Title": TITLE, "Lap": lap, "Laps": t["distance_laps"], "Rows": rows, "Page": 0,
            "LeadChanges": lead_changes(t, lap), "Highlight": car_of(t, leader(t, lap)) if lap else "",
            "Tag": "REPLAY", "Credit": t["source"]["credit"]}


def tower_final(t, page=0):
    rows = []
    for r in t["finishers"]:
        down = t["distance_laps"] - r["laps"]
        gap = t["margin_seconds"] if r["pos"] == 2 and not down else ""
        rows.append(f"{r['pos']}|{r['car']}|{r['driver']}|{gap}|{down or ''}|{r['laps_led'] or ''}")
    return {"Mode": "ORDER", "Title": TITLE, "Lap": t["distance_laps"], "Laps": t["distance_laps"], "Rows": rows,
            "Page": page, "LeadChanges": t["lead_changes"], "Highlight": t["finishers"][0]["car"],
            "Tag": "REPLAY", "Credit": t["source"]["credit"]}


def finish(t, top=4):
    rows = []
    for r in t["finishers"][:top]:
        gap = t["margin_seconds"] if r["pos"] == 2 else ""
        rows.append(f"{r['pos']}|{r['car']}|{r['driver']}|{gap}|{r['laps_led']}")
    return {"Title": TITLE, "Margin": t["margin_seconds"], "Rows": rows, "Laps": t["distance_laps"],
            "LeadChanges": t["lead_changes"], "Tag": "REPLAY", "Credit": t["source"]["credit"]}


def main():
    a = sys.argv[1:]
    t = load()
    if a[:1] == ["leaders"]:
        for r in t["leader_runs"]:
            span = f"{r['first']}-{r['last']}" if r["last"] > r["first"] else str(r["first"])
            print(f"{span:>8}  #{car_of(t, r['driver']):<3} {r['driver']}")
        return
    if a[:1] == ["finish"]:
        print(json.dumps(finish(t, int(a[a.index("--top") + 1]) if "--top" in a else 4)))
        return
    if a[:1] == ["tower"] and "--final" in a:
        print(json.dumps(tower_final(t, int(a[a.index("--page") + 1]) if "--page" in a else 0)))
        return
    if a[:1] == ["tower"] and "--lap" in a:
        lap = int(a[a.index("--lap") + 1])
        if not 0 <= lap <= t["distance_laps"]:
            sys.exit(f"lap {lap} is not 0-{t['distance_laps']}")
        print(json.dumps(tower_led(t, lap)))
        return
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
