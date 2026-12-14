#!/usr/bin/env python3
"""The left panel's state (UpdateLeftPanel parameters) for each Classic, from its data file only.

    scripts/left_panel.py g7 --moment "THE SHOT"   # Game 7: key moments, filled in up to that moment
    scripts/left_panel.py kobe --period 3          # Kobe's 81: points by quarter through the 3rd
    scripts/left_panel.py kobe --fga 40            #   ... through his 40th field-goal attempt
    scripts/left_panel.py kobe --fga 40 --bug      # UpdateScoreBug for Kobe's 81 at that point (--final: 122-104)
    scripts/left_panel.py rams --upto 187          # Rams-Chiefs: touchdowns through play index 187
    scripts/left_panel.py sb51 --upto 152          # Super Bowl LI: the comeback from 28-3 through play index 152
    scripts/left_panel.py ws --upto 80             # World Series Game 1: line score through play index 80
    scripts/left_panel.py ohtani --upto 60         # NLCS Game 4: Ohtani's home runs and strikeouts by inning
    scripts/left_panel.py check                    # every final state against the facts it must add up to

Every number is counted from the data file's plays (or quoted facts for Game 7); a row whose moment hasn't come
yet has an empty value (drawn dim as "—"). The credit is the data file's own credit line.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import g7  # noqa: E402
import rams_chiefs as rc  # noqa: E402
import ws_g1 as w  # noqa: E402

DATA = os.path.join(HERE, "..", "data", "classics")
KOBE_CREDIT = "Play-by-play: ESPN game summary"
OHTANI = "ohtas001"
ORD = {1: "1ST", 2: "2ND", 3: "3RD"}


def ordinal(n):
    return ORD.get(n, f"{n}TH")


def payload(kicker, title, rows, latest, credit):
    return {"Kicker": kicker, "Title": title, "Rows": rows, "Latest": latest, "Tag": "REPLAY", "Credit": credit}


def load(name):
    with open(os.path.join(DATA, name), encoding="utf-8") as f:
        return json.load(f)


# ---------- Game 7: THE BLOCK / THE SHOT / THE STOP / FINAL, filling in as they happen ----------

G7_ORDER = ["opener", "end of the 1st", "halftime", "end of the 3rd", "tied at 89, 1:56", "THE BLOCK", "THE SHOT",
            "THE STOP", "free throw, 10.6", "final"]


def g7_state(t, moment):
    fx = t["facts"]
    reached = G7_ORDER.index(moment)
    a, h = t["away"]["short"], t["home"]["short"]
    rows_def = [
        ("THE BLOCK", "THE BLOCK", f"{fx['block']['away']}-{fx['block']['home']}", f"{fx['block']['clock']} · James on Iguodala"),
        ("THE SHOT", "THE SHOT", f"{fx['shot']['away']}-{fx['shot']['home']}", f"{fx['shot']['clock']} · Irving over Curry"),
        ("THE STOP", "THE STOP", f"{fx['shot']['away']}-{fx['shot']['home']}", "Love on Curry: a missed three"),
        ("final", "FINAL", f"{fx['final']['away']}-{fx['final']['home']}", f"{a} wins the series {t['away']['series']}"),
    ]
    # A moment's row appears when it happens, never before (no labels waiting for moments still to come).
    rows = [f"{label}|{value}|{note}|" for key, label, value, note in rows_def if reached >= G7_ORDER.index(key)]
    latest = len(rows)
    return payload(f"KEY MOMENTS · {a}-{h}", "2016 NBA FINALS · GAME 7", rows, latest, t["credit"])


# ---------- Kobe's 81: points by quarter, building to 81 ----------

def kobe_state(timeline, played):
    """played: Kobe's events so far (fg and ft, in order, as replay_shotchart plays them)."""
    pts = [0, 0, 0, 0]
    for e in played:
        if e["made"]:
            pts[e["period"] - 1] += e["value"] if e["kind"] == "fg" else 1
    total = sum(pts)
    now = played[-1]["period"] if played else 1
    rows, run = [], 0
    for q in range(4):
        run += pts[q]
        started = q + 1 <= now
        rows.append(f"{ordinal(q + 1)} QUARTER|{pts[q] if started else ''}|{f'TOTAL {run}' if started else ''}|"
                    f"{run / 81:.4f}" if started and run else f"{ordinal(q + 1)} QUARTER|{pts[q] if started else ''}||")
    return payload("POINTS BY QUARTER", f"KOBE BRYANT · {total} PTS", rows, now, KOBE_CREDIT)


def kobe_bug(timeline, played, final=False, end_of=None):
    """UpdateScoreBug parameters at Kobe's last event so far (or the end of period end_of): the team scores and
    clock the timeline records with it."""
    e = played[-1] if played else timeline["events"][0]
    ends = [x for x in timeline["events"] if x["kind"] == "end"]
    if end_of:
        e = ends[end_of - 1]
        final = end_of == timeline["periods"]
    if final:
        e = ends[-1]
    status = "FINAL" if final else f"END {ordinal(e['period'])}" if end_of else ordinal(e["period"])
    return {"Home": timeline["home"]["abbr"], "HomeScore": str(e["home"]), "Away": timeline["away"]["abbr"],
            "AwayScore": str(e["away"]), "Clock": "" if final or end_of else e["clock"], "Status": status}


def kobe_events():
    import replay_shotchart
    timeline, events = replay_shotchart.load_timeline()
    return timeline, events


# ---------- football: scoring plays from the score changes ----------

def scores(t):
    """[(play index, qtr, clock, team, points, kind)] for each score change, from the data's own scores."""
    out, prev = [], (0, 0)
    for i, p in enumerate(t["plays"]):
        s = (p["away_score"], p["home_score"])
        if s != prev:
            side = 0 if s[0] != prev[0] else 1
            team = (t["away"], t["home"])[side]
            pts = s[side] - prev[side]
            kind = p["type"]
            out.append((i, p["qtr"], p["clock"], team, pts, kind, p.get("posteam"), s))
            prev = s
    return out


def td_kind(team, kind, posteam):
    if team != posteam and kind in ("pass", "run"):
        return "RETURN"
    return {"pass": "PASS", "run": "RUN"}.get(kind, kind.upper())


def rams_state(t, upto):
    sc = [x for x in scores(t) if x[0] <= upto]
    tds = []
    for k, (i, q, clock, team, pts, kind, pos, s) in enumerate(sc):
        if pts != 6:
            continue
        after = s
        if k + 1 < len(sc) and sc[k + 1][0] == i + 1 and sc[k + 1][4] in (1, 2):
            after = sc[k + 1][7]   # with the try
        tds.append((q, clock, team, td_kind(team, kind, pos), after))
    shown = tds[-7:]
    a, h = rc.on_air(t["away"]), rc.on_air(t["home"])
    rows = [f"Q{q} {rc.clock_text(clock)} {rc.on_air(team)} TD|{s[0]}-{s[1]}|{kind}|" for q, clock, team, kind, s in shown]
    if not rows:
        rows = [f"NO TOUCHDOWNS YET|0-0||"]
    return payload(f"TOUCHDOWNS · {a}-{h}", f"{len(tds)} TDS · {a} {t['plays'][upto]['away_score']}, {h} {t['plays'][upto]['home_score']}"
                   if tds else f"{a} AT {h}", rows, len(rows) if tds else 0, t["source"]["credit"])


def sb51_state(t, upto):
    """The comeback: from ATL 28-3 through each New England score (rows NE-ATL)."""
    sc = scores(t)
    start = next(k for k, x in enumerate(sc) if x[7] == (3, 28))
    td = sc[start - 1] if sc[start - 1][4] == 6 else sc[start]   # the touchdown before its extra point
    ne = t["away"]
    rows = [f"Q{td[1]} {rc.clock_text(td[2])} ATL TD|3-28|the deficit|"]
    latest = 1
    k = start + 1
    while k < len(sc) and sc[k][0] <= upto:
        i, q, clock, team, pts, kind, pos, s = sc[k]
        if team == ne and pts in (6, 3):
            label = f"{'OT' if q == 5 else f'Q{q}'} {rc.clock_text(clock)} NE {'TD' if pts == 6 else 'FG'}"
            after, note = s, ("missed PAT" if pts == 6 else "")
            if k + 1 < len(sc) and sc[k + 1][0] <= upto and sc[k + 1][0] <= i + 2 and sc[k + 1][4] in (1, 2) and sc[k + 1][3] == ne:
                after = sc[k + 1][7]
                note = "+2" if sc[k + 1][4] == 2 else ""
                k += 1
            if q == 5:
                note = "wins in overtime"
            rows.append(f"{label}|{after[0]}-{after[1]}|{note}|")
            latest = len(rows)
        k += 1
    s = (t["plays"][upto]["away_score"], t["plays"][upto]["home_score"])
    return payload("COMEBACK · NE-ATL", f"NE {s[0]}, ATL {s[1]}", rows, latest, t["source"]["credit"])


# ---------- baseball ----------

def ws_state(t, upto):
    """Line score through play index upto: runs by inning for each team, then R."""
    plays = t["plays"][: upto + 1]
    innings = max(p["inning"] for p in t["plays"])
    runs = {"top": [None] * innings, "bottom": [None] * innings}
    for p in plays:
        side = "away" if p["half"] == "top" else "home"
        r = p[side + "_after"] - p[side + "_before"]
        cur = runs[p["half"]][p["inning"] - 1]
        runs[p["half"]][p["inning"] - 1] = (cur or 0) + r
    last = plays[-1] if plays else {"half": "top", "inning": 1, "away_after": 0, "home_after": 0}
    # A table: a heading row (innings 1..N and R), then one row per team; an inning not yet played is "-".
    rows = ["=|R|=" + " ".join(str(i + 1) for i in range(innings)) + "|"]
    for half, side in (("top", "away"), ("bottom", "home")):
        line = " ".join("-" if r is None else str(r) for r in runs[half])
        rows.append(f"{w.on_air(t[side])}|{last[side + '_after']}|={line}|")
    return payload(f"LINE SCORE · INNINGS 1-{innings}", f"{'TOP' if last['half'] == 'top' else 'BOT'} {last['inning']}",
                   rows, (2 if last["half"] == "top" else 3) if plays else 0, t["source"]["credit"])


def ohtani_state(t, upto):
    """His home runs (batting) and strikeouts (pitching) by inning, through play index upto."""
    hr, k = {}, {}
    for p in t["plays"][: upto + 1]:
        if not p["pa_end"]:
            continue
        if p["batter"] == OHTANI and p["kind"] == "HR":
            hr[p["inning"]] = hr.get(p["inning"], 0) + 1
        if p["pitcher"] == OHTANI and p["kind"] == "K":
            k[p["inning"]] = k.get(p["inning"], 0) + 1
    last = t["plays"][upto]["inning"] if upto >= 0 else 0
    rows, latest = [], 0
    innings = max([7] + [p["inning"] for p in t["plays"] if OHTANI in (p["batter"], p["pitcher"])])
    for inn in range(1, innings + 1):
        parts = []
        if k.get(inn):
            parts.append(f"{k[inn]} K")
        if hr.get(inn):
            parts.append(f"{hr[inn]} HR")
        value = " · ".join(parts) if inn <= last else ""
        note = ("HOME RUN" if hr.get(inn) else "") if inn <= last else ""
        rows.append(f"{ordinal(inn)} INNING|{value if value else ('0 K' if inn <= last else '')}|{note}|")
        if inn <= last and parts:
            latest = inn
    total_hr, total_k = sum(hr.values()), sum(k.values())
    return payload("TWO-WAY · BY INNING", f"OHTANI · {total_hr} HR · {total_k} K", rows, latest, t["source"]["credit"])


# ---------- CLI ----------

def check():
    problems = []
    t = g7.load()
    s = g7_state(t, "final")
    if any(r.split("|")[1] == "" for r in s["Rows"]) or s["Rows"][-1].split("|")[1] != "93-89":
        problems.append(f"g7 final rows {s['Rows']}")
    if any(r.split("|")[1] for r in g7_state(t, "opener")["Rows"]):
        problems.append("g7: a moment is filled in at the opener")
    timeline, events = kobe_events()
    s = kobe_state(timeline, events)
    if sum(int(r.split("|")[1]) for r in s["Rows"]) != 81:
        problems.append(f"kobe: quarters {s['Rows']} don't add up to 81")
    ends = [e for e in timeline["events"] if e["kind"] == "end"]
    run = 0
    for q, r in enumerate(s["Rows"]):
        run += int(r.split("|")[1])
        if run != ends[q]["pts"]:
            problems.append(f"kobe: through Q{q + 1} {run}, the data's end-of-quarter total is {ends[q]['pts']}")
    r = load("rams_chiefs_2018.json")
    s = rams_state(r, len(r["plays"]) - 1)
    if s["Rows"][-1].split("|")[1] != "51-54" or s["Title"] != "14 TDS · KC 51, LAR 54":
        problems.append(f"rams: {s['Title']} {s['Rows'][-1]}")
    b = load("super_bowl_51.json")
    s = sb51_state(b, len(b["plays"]) - 1)
    if [x.split("|")[1] for x in s["Rows"]] != ["3-28", "9-28", "12-28", "20-28", "28-28", "34-28"]:
        problems.append(f"sb51 rows {s['Rows']}")
    t = load("ws_2024_g1.json")
    s = ws_state(t, len(t["plays"]) - 1)
    if s["Rows"][0] != "=|R|=" + " ".join(str(i) for i in range(1, 11)) + "|":
        problems.append(f"ws heading row {s['Rows'][0]}")
    for row, side in zip(s["Rows"][1:], ("away", "home")):
        label, total, line, _ = row.split("|")
        if sum(int(x) for x in line.lstrip("=").split() if x != "-") != int(total) or int(total) != t["plays"][-1][side + "_after"]:
            problems.append(f"ws line {row}")
    n = load("nlcs_2025_g4.json")
    s = ohtani_state(n, len(n["plays"]) - 1)
    if s["Title"] != "OHTANI · 3 HR · 10 K":
        problems.append(f"ohtani: {s['Title']}")
    for st in (s,):
        if len(st["Rows"]) > 7:
            problems.append("ohtani: more rows than fit over the four-line Retrosheet credit")
    for p in problems:
        print("FAIL", p)
    print("FAILED" if problems else "PASS")
    return 1 if problems else 0


def main(argv):
    if not argv:
        sys.exit(__doc__)
    what, a = argv[0], argv[1:]
    if what == "check":
        return check()
    arg = lambda k: a[a.index(k) + 1] if k in a else None  # noqa: E731
    if what == "g7":
        out = g7_state(g7.load(), arg("--moment") or "final")
    elif what == "kobe":
        timeline, events = kobe_events()
        if arg("--fga"):
            n, played = int(arg("--fga")), []
            fga = 0
            for e in events:
                if e["kind"] == "fg":
                    fga += 1
                    if fga > n:
                        break
                played.append(e)
        else:
            played = [e for e in events if e["period"] <= int(arg("--period") or 4)]
        end_of = int(arg("--period")) if arg("--period") and not arg("--fga") else None
        out = kobe_bug(timeline, played, "--final" in a, end_of) if "--bug" in a else kobe_state(timeline, played)
    else:
        files = {"rams": "rams_chiefs_2018.json", "sb51": "super_bowl_51.json", "ws": "ws_2024_g1.json",
                 "ohtani": "nlcs_2025_g4.json"}
        t = load(files[what])
        upto = int(arg("--upto")) if arg("--upto") else len(t["plays"]) - 1
        out = {"rams": rams_state, "sb51": sb51_state, "ws": ws_state, "ohtani": ohtani_state}[what](t, upto)
    print(json.dumps(out))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
