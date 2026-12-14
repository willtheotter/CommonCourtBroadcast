#!/usr/bin/env python3
"""2016 NBA Finals Game 7, the last 5:00: both teams' shots on one court (CC Shot Chart, UpdateTeamShotChart).

    scripts/g7_last5.py build <summary.json>   # once: ESPN's game summary (kept outside the repo) -> the data file
    scripts/g7_last5.py payload [--upto N]     # UpdateTeamShotChart parameters (all shots, or the first N)
    scripts/g7_last5.py check                  # the data adds up (exit 0 / 1)

Source: ESPN's game summary for the game (event 400878160), the same source and terms as Kobe's 81 (retrieved once
for a non-commercial portfolio demo; only the processed shots below are kept, in data/classics/
nba_finals_2016_g7_last5.json). Shots are plotted where ESPN puts them, in its frame (feet, hoop at 25, 0).

The check: each team's points from its made field goals and free throws in the window equal its score change
from the last play before 5:00 to the final (Cavaliers 93, Warriors 89, the final on the Wikipedia-sourced
bug); both teams' attempts add up to the shots plotted. Nothing is filled in: a shot without a coordinate stops
the build.
"""
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "data", "classics", "nba_finals_2016_g7_last5.json")
FACTS = os.path.join(HERE, "..", "data", "classics", "nba_finals_2016_g7.json")
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import team_colors as tc  # noqa: E402

EVENT = 400878160
WINDOW = 300  # seconds left in the 4th
TITLE = "GAME 7 · LAST 5:00"


def secs(display):
    if ":" in display:
        m, s = display.split(":")
        return int(m) * 60 + float(s)
    return float(display)


def build(path):
    raw = open(path, "rb").read()
    d = json.loads(raw)
    comp = d["header"]["competitions"][0]
    if str(d["header"]["id"]) != str(EVENT):
        sys.exit(f"{path} is event {d['header']['id']}, not {EVENT}.")
    side = {c["team"]["id"]: c["homeAway"] for c in comp["competitors"]}   # team id -> away / home
    q4 = [p for p in d["plays"] if p["period"]["number"] == 4]
    before = [p for p in q4 if secs(p["clock"]["displayValue"]) > WINDOW][-1]
    win = [p for p in q4 if secs(p["clock"]["displayValue"]) <= WINDOW]
    shots, fts = [], []
    for p in win:
        if not p.get("shootingPlay"):
            continue
        text = " ".join(p["text"].split())
        team = side[p["team"]["id"]]
        row = {"seq": int(p["sequenceNumber"]), "clock": p["clock"]["displayValue"], "team": team,
               "made": bool(p["scoringPlay"]), "text": text}
        if "free throw" in text.lower():
            fts.append(row)
            continue
        c = p.get("coordinate") or {}
        if c.get("x") is None or c.get("y") is None or c["x"] < 0:
            sys.exit(f"seq {row['seq']}: no coordinate for \"{text}\"; not guessing one.")
        row.update(value=3 if "three point" in text.lower() else 2, x=c["x"], y=c["y"])
        if row["made"] and p.get("scoreValue") != row["value"]:
            sys.exit(f"seq {row['seq']}: scoreValue {p.get('scoreValue')} but the text says {row['value']}.")
        shots.append(row)
    out = {
        "game": "2016 NBA Finals, Game 7",
        "window": "4th quarter, 5:00 to the final buzzer",
        "source": {
            "name": "ESPN game summary (play-by-play)",
            "url": f"https://site.api.espn.com/apis/site/v2/sports/basketball/nba/summary?event={EVENT}",
            "retrieved": "2026-12-13",
            "sha256": hashlib.sha256(raw).hexdigest(),
            "terms": "Retrieved once for a non-commercial portfolio demo, as Kobe's 81; only these processed shots are kept.",
        },
        "court": {"units": "ft", "width": 50, "hoop": {"x": 25, "y": 0}},
        "start": {"clock": before["clock"]["displayValue"], "away": int(before["awayScore"]), "home": int(before["homeScore"])},
        "final": {"away": int(q4[-1]["awayScore"]), "home": int(q4[-1]["homeScore"])},
        "shots": shots,
        "free_throws": fts,
    }
    with open(DATA, "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print(f"wrote {os.path.relpath(DATA)}: {len(shots)} shots, {len(fts)} free throws")


def load():
    return json.load(open(DATA, encoding="utf-8")), json.load(open(FACTS, encoding="utf-8"))


def made_att(rows):
    return f"{sum(r['made'] for r in rows)}-{len(rows)}"


def teams(d, facts, shots, fts):
    rows = []
    for side in ("away", "home"):
        s = [r for r in shots if r["team"] == side]
        f = [r for r in fts if r["team"] == side]
        rows.append(f"{facts[side]['label']}|{tc.bar(facts[side]['short'])}|{made_att(s)}|"
                    f"{made_att([r for r in s if r['value'] == 3])}|{made_att(f)}")
    return rows


def payload(upto=None):
    d, facts = load()
    shots = d["shots"][:upto] if upto is not None else d["shots"]
    last_seq = shots[-1]["seq"] if shots else 0
    fts = [r for r in d["free_throws"] if r["seq"] <= last_seq] if upto is not None else d["free_throws"]
    return {
        "Title": TITLE,
        "Teams": teams(d, facts, shots, fts),
        "Shots": [f"{r['x']}|{r['y']}|{int(r['made'])}|{r['value']}|{r['seq']}|{0 if r['team'] == 'away' else 1}" for r in shots],
        "Latest": last_seq if upto is not None else 0,
    }


def until_clock(clock):
    """The sequence number of the last play (shot or free throw) at or before this game clock (seconds left, whole
    seconds: the bug's 10.6 is ESPN's 10.0)."""
    d, _ = load()
    rows = d["shots"] + d["free_throws"]
    return max(r["seq"] for r in rows if secs(r["clock"]) >= int(clock))


def payload_until(seq):
    """UpdateTeamShotChart parameters for every play up to this sequence number; the latest shot is ringed."""
    d, facts = load()
    shots = [r for r in d["shots"] if r["seq"] <= seq]
    fts = [r for r in d["free_throws"] if r["seq"] <= seq]
    return {
        "Title": TITLE,
        "Teams": teams(d, facts, shots, fts),
        "Shots": [f"{r['x']}|{r['y']}|{int(r['made'])}|{r['value']}|{r['seq']}|{0 if r['team'] == 'away' else 1}" for r in shots],
        "Latest": shots[-1]["seq"] if shots else 0,
    }


def checks():
    d, facts = load()
    out = []
    for side in ("away", "home"):
        pts = sum(r["value"] for r in d["shots"] if r["team"] == side and r["made"]) + \
              sum(1 for r in d["free_throws"] if r["team"] == side and r["made"])
        out.append((f"{facts[side]['label']} points in the window", d["final"][side] - d["start"][side], pts))
        out.append((f"{facts[side]['label']} final", facts["facts"]["final"][side], d["final"][side]))
    p = payload()
    plotted = sum(int(t.split("|")[2].split("-")[1]) for t in p["Teams"])
    out.append(("attempts add up to the shots plotted", len(p["Shots"]), plotted))
    out.append(("every shot is on the half court", len(d["shots"]),
                sum(1 for r in d["shots"] if 0 <= r["x"] <= 50 and -5.25 <= r["y"] <= 41.75)))
    return out


def main():
    a = sys.argv[1:]
    if a[:1] == ["build"] and len(a) == 2:
        build(a[1])
    elif a[:1] == ["payload"]:
        upto = int(a[2]) if a[1:2] == ["--upto"] else None
        print(json.dumps(payload(upto), ensure_ascii=False))
    elif a[:1] == ["check"]:
        bad = 0
        for what, want, got in checks():
            ok = want == got
            bad += not ok
            print(f"  {'PASS' if ok else 'FAIL'}: {what}: {got}" + ("" if ok else f" (expected {want})"))
        print("PASS" if not bad else f"FAIL: {bad} check(s)")
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
