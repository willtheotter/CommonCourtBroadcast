#!/usr/bin/env python3
"""Replay the Classic Rams 54, Chiefs 51 (Mon Nov 19, 2018) into the football bug, QB duel, pass chart and
lower third over Remote Control, then check every ground-truth number against what the graphics show.

    scripts/replay_rams_chiefs.py --dry-run          # every update built and checked, nothing sent; run this first
    scripts/replay_rams_chiefs.py                    # 20x (about 3 minutes), pass chart for Mahomes
    scripts/replay_rams_chiefs.py --speed 5 --qb goff
    scripts/replay_rams_chiefs.py --jump             # start about a minute of game time before Goff to Everett

Each play is sent at its snap: the bug moves to that snap (score after the play before, down & distance,
possession), and the play before's result reaches the QB duel and the pass chart. So the clock steps from
snap to snap instead of running. The card slot holds one graphic: the pass chart is on air while the chosen
quarterback's team has the ball, the QB duel otherwise. Every touchdown gets a lower third, built only from
that play's fields (scorer, kind, passer, yards for passes and runs; a return's yards aren't in the data, so
none are shown), tagged REPLAY, on air for 6 seconds.

At the end it reads the graphics back and checks the ground truth (scripts/verify_rams_chiefs.py): final and
quarter scores from the bug, both QB lines from the duel, the chosen QB's line from the pass chart, the 14
touchdowns and Ebukam's two from the lower thirds, and the go-ahead score (bug and lower third when Goff to
Everett is on air). Prints PASS or FAIL (exit 0 / 1). Data: nflverse play-by-play, CC BY 4.0; the credit is on
the duel and the pass chart. Talks to 127.0.0.1:30010 only, calling allowlisted functions.
"""
import argparse
import json
import os
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
import pacing  # noqa: E402
sys.dont_write_bytecode = True
import camera_cue  # noqa: E402
import left_panel as lp  # noqa: E402
import rams_chiefs as rc  # noqa: E402
import verify_rams_chiefs as vr  # noqa: E402

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
SPEEDS = pacing.SPEEDS
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
TRUTH = vr.TRUTH
KIND_TEXT = {"fumble return": "Fumble return TD", "interception return": "Interception return TD", "return": "Return TD"}


# ---------- game ----------

def game_time(p):
    m, s = p["clock"].split(":")
    return (p["qtr"] - 1) * 900 + 900 - (int(m) * 60 + int(s))


def lower_third(t, i):
    """UpdateLowerThird parameters for the touchdown on play i, from that play's fields only."""
    p = t["plays"][i]
    td = p["td"]
    if td["kind"] == "pass":
        what = f"{td['yards']}-yd TD pass from {td['passer']}"
    elif td["kind"] == "rush":
        what = f"{td['yards']}-yd TD run"
    else:
        what = KIND_TEXT.get(td["kind"], "Return TD")
    team = td["team"]
    other = t["away"] if team == t["home"] else t["home"]
    score = {t["home"]: p["home_score"], t["away"]: p["away_score"]}
    sub = f"{what} · {rc.on_air(team)} {score[team]}, {rc.on_air(other)} {score[other]}"
    return {"Headline": td["player"], "Subtitle": sub, "Tag": "REPLAY", "AccentColor": tc.bar(rc.on_air(team))}


def card_for(t, p, qb):
    """Which card is on air at this snap: the pass chart while the chosen QB's team has the ball."""
    team = next((t["plays"][i]["posteam"] for i, _ in rc.attempts(t, rc.PASSERS[qb])), None)
    return "pass" if p.get("posteam") == team else "duel"


def events(t, start, qb):
    """(play index, game time, bug state, duel or None, pass or None, lower third or None, card)."""
    plays = t["plays"]
    passer = rc.PASSERS[qb]
    out = []
    for i in range(start, len(plays)):
        p = plays[i]
        prev = plays[i - 1] if i > 0 else None
        duel = pas = lt = None
        if prev and (prev.get("pass") or prev.get("rush")):
            duel = rc.duel_state(t, upto=i - 1)
            if prev.get("pass") and prev["pass"]["passer"] == passer:
                pas = rc.pass_state(t, qb, upto=i - 1)
        if prev and "td" in prev and i - 1 >= start:
            lt = lower_third(t, i - 1)
        out.append((i, game_time(p), rc.bug_state(t, i), duel, pas, lt, card_for(t, p, qb)))
    return out


def final_states(t, qb):
    """After the last play: the bug's FINAL, and the duel and pass chart counted from the timeline (not the
    ground truth, so the end check really compares the timeline with it)."""
    last = len(t["plays"]) - 1
    bug = rc.bug_state(t, last, after=True)
    bug.update(Quarter="", Clock="", Status="FINAL", Down=0, Distance=0, bGoalToGo=False, Possession="")
    return bug, rc.duel_state(t, upto=last), rc.pass_state(t, qb, upto=last)


def jump_start(t):
    """About a minute of game time before Goff to Everett (40 yards): the first play at most 60 s before it."""
    plays = t["plays"]
    g = TRUTH["go_ahead"]
    k = next(i for i, p in enumerate(plays) if "td" in p and p["td"]["player"] == g["player"] and p["td"]["yards"] == g["yards"])
    return next(i for i, p in enumerate(plays) if game_time(plays[k]) - game_time(p) <= 60)


# ---------- checks (dry run: on the states built; live: on what the graphics read back) ----------

def check_payloads(ev):
    problems = []
    for i, _, bug, duel, pas, lt, _ in ev:
        if not (0 <= bug["Down"] <= 4) or (bug["Down"] and not bug["bGoalToGo"] and not 1 <= bug["Distance"] <= 99):
            problems.append(f"play {i}: bug down/distance {bug['Down']} & {bug['Distance']}")
        if pas:
            cmp_, att = map(int, pas["CmpAtt"].split("-"))
            if len(pas["Attempts"]) != att:
                problems.append(f"play {i}: pass chart has {len(pas['Attempts'])} attempts for {pas['CmpAtt']}")
        if lt and (len(lt["Headline"]) > 32 or len(lt["Subtitle"]) > 56):
            problems.append(f"play {i}: lower third too long: {lt['Headline']!r} / {lt['Subtitle']!r}")
    return problems


def truth_checks(got):
    """got: what the graphics showed (or, in a dry run, what was built). Yields (what, expected, got)."""
    q = TRUTH["qb"]
    yield "final LAR (bug)", str(TRUTH["final"]["LA"]), got["home_score"]
    yield "final KC (bug)", str(TRUTH["final"]["KC"]), got["away_score"]
    yield "bug status", "FINAL", got["clock_line"]
    if got.get("quarters"):
        yield "KC by quarter (bug)", TRUTH["quarters"]["KC"], got["quarters"]["KC"]
        yield "LAR by quarter (bug)", TRUTH["quarters"]["LA"], got["quarters"]["LA"]
    m, g = q["Patrick Mahomes"], q["Jared Goff"]
    yield "Mahomes line (duel)", f"{m['cmp']}/{m['att']}|{m['yds']}|{m['td']}|{m['int']}", got["away_line"]
    yield "Goff CMP/ATT, YDS, TD (duel)", f"{g['cmp']}/{g['att']}|{g['yds']}|{g['td']}", got["home_line"].rsplit("|", 1)[0]
    yield "Goff rush TD note (duel)", f"+{TRUTH['goff_rush_td']} RUSH TD", got["home_note"]
    p = q[rc.PASSERS[got["qb"]]]
    want = f"{p['cmp']}/{p['att']}|{p['yds']}|{p['td']}"
    yield f"{rc.PASSERS[got['qb']]} CMP/ATT, YDS, TD (pass chart)", want, got["pass_totals"].rsplit("|", 1)[0]
    if p["int"] is not None:
        yield f"{rc.PASSERS[got['qb']]} INT (pass chart)", str(p["int"]), got["pass_totals"].rsplit("|", 1)[1]
    yield "pass chart: no location", "0", got["pass_noloc"]
    lts = got["lower_thirds"]
    if got["full"]:
        yield "touchdown lower thirds", TRUTH["touchdowns"], len(lts)
        e = TRUTH["ebukam"]
        mine = sorted(s.split(" · ")[0] for h, s in lts if h == e["player"])
        yield f"{e['player']} lower thirds", sorted(KIND_TEXT[k] for k in e["kinds"]), mine
    ga = got.get("go_ahead")
    yield "Goff to Everett 40-yd TD lower third", True, bool(ga)
    if ga:
        yield "  ...bug clock when it's on air", "4TH 1:49", ga["clock_line"]
        yield "  ...LAR led after it (bug)", True, int(ga["home_score"]) > int(ga["away_score"])
        yield "  ...LAR trailed before it (bug)", True, int(ga["home_before"]) < int(ga["away_before"])


def report(checks):
    fails = 0
    for what, want, got in checks:
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    print("PASS" if not fails else f"FAIL: {fails} check(s)")
    return fails


# ---------- Remote Control ----------

def put(route, body):
    req = urllib.request.Request(RC + route, data=json.dumps(body).encode(), method="PUT", headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, resp.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()
    except urllib.error.URLError:
        sys.exit("Remote Control is not answering on 127.0.0.1:30010. Is Unreal open?")


def find_actor(cls):
    for name in [cls] + [f"{cls}_{i}" for i in range(10)]:
        path = f"{LEVEL_PREFIX}.{name}"
        if put("/remote/object/describe", {"ObjectPath": path})[0] == 200:
            return path
    sys.exit(f"No {cls} actor found in level Main. Place one (see docs).")


def call(obj, function, params):
    code, body = put("/remote/object/call", {"ObjectPath": obj, "FunctionName": function, "Parameters": params, "GenerateTransaction": False})
    if code != 200:
        sys.exit(f"{function} on {obj} failed: HTTP {code} {body.strip()}\nCheck the allowlist rows in the docs.")
    if function == "TakeIn":
        # A refused TakeIn (overlap, facing away) still answers 200: read what it did.
        code, body = put("/remote/object/property", {"ObjectPath": obj, "PropertyName": "LastTakeIn", "Access": "READ_ACCESS"})
        last = json.loads(body).get("LastTakeIn", "") if code == 200 else f"unreadable (HTTP {code})"
        if not last.startswith("on air"):
            sys.exit(f"TakeIn on {obj.rsplit('.', 1)[-1]}: {last} (see the editor log).")


def read(obj, prop):
    code, body = put("/remote/object/property", {"ObjectPath": obj, "PropertyName": prop, "Access": "READ_ACCESS"})
    if code != 200:
        sys.exit(f"Reading {prop} on {obj} failed: HTTP {code}")
    v = list(json.loads(body).values())[0]
    return v if isinstance(v, str) else json.dumps(v) if isinstance(v, (list, dict)) else str(v)


# ---------- main ----------

def describe(t, i, bug, lt):
    p = t["plays"][i]
    dd = f"{bug['Down']}&{'G' if bug['bGoalToGo'] else bug['Distance']}" if bug["Down"] else ""
    line = f"Q{p['qtr']} {bug['Clock']:>5}  {bug['AwayName']} {bug['AwayScore']:>2}  {bug['HomeName']} {bug['HomeScore']:>2}  {dd:<5} {p.get('type') or '-':<11}"
    if lt:
        line += f"  TD: {lt['Headline']}, {lt['Subtitle']}"
    return line


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="game seconds per real second (default 20; the demo uses 3)")
    ap.add_argument("--qb", default="mahomes", choices=sorted(rc.PASSERS), help="whose passes the pass chart shows")
    ap.add_argument("--jump", action="store_true", help="start about a minute of game time before Goff to Everett")
    ap.add_argument("--hold", type=float, default=0.0, help="real seconds to pause on Goff to Everett (the go-ahead TD), its lower third up")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()

    t = rc.load()
    bad = [what for what, want, got in vr.checks(t) if want != got]
    if bad:
        sys.exit(f"The timeline fails its own ground-truth check ({', '.join(bad)}); run scripts/verify_rams_chiefs.py. Not replaying it.")
    start = jump_start(t) if args.jump else 0
    ev = events(t, start, args.qb)
    fbug, fduel, fpass = final_states(t, args.qb)
    print(f"{t['title']}, {t['date']}, {t['venue']}: {len(ev)} plays from Q{t['plays'][start]['qtr']} "
          f"{t['plays'][start]['clock']}, {args.speed}x, pass chart for {rc.PASSERS[args.qb]}"
          + (" (dry run)" if args.dry_run else ""))

    if args.dry_run:
        lts, ga, qscores = [], None, {"KC": [], "LA": []}
        prev_bug = None
        for i, _, bug, _, _, lt, _ in ev:
            print(describe(t, i, bug, lt))
            if lt:
                lts.append((lt["Headline"], lt["Subtitle"]))
                if lt["Headline"] == TRUTH["go_ahead"]["player"] and lt["Subtitle"].startswith(f"{TRUTH['go_ahead']['yards']}-yd"):
                    ga = {"clock_line": f"{bug['Quarter']} {bug['Clock']}", "home_score": bug["HomeScore"], "away_score": bug["AwayScore"],
                          "home_before": prev_bug["HomeScore"], "away_before": prev_bug["AwayScore"]}
            if prev_bug and prev_bug["Quarter"] != bug["Quarter"]:
                qscores["KC"].append(int(prev_bug["AwayScore"])); qscores["LA"].append(int(prev_bug["HomeScore"]))
            prev_bug = bug
        qscores["KC"].append(int(fbug["AwayScore"])); qscores["LA"].append(int(fbug["HomeScore"]))
        got = {"home_score": fbug["HomeScore"], "away_score": fbug["AwayScore"], "clock_line": fbug["Status"],
               "away_line": f"{fduel['AwayCmpAtt'].replace('-', '/')}|{fduel['AwayYards']}|{fduel['AwayTD']}|{fduel['AwayINT']}",
               "home_line": f"{fduel['HomeCmpAtt'].replace('-', '/')}|{fduel['HomeYards']}|{fduel['HomeTD']}|{fduel['HomeINT']}",
               "home_note": fduel["HomeNote"], "qb": args.qb,
               "pass_totals": f"{fpass['CmpAtt'].replace('-', '/')}|{fpass['Yards']}|{fpass['TD']}|{fpass['INT']}",
               "pass_noloc": str(sum(1 for a in fpass["Attempts"] if a.startswith("||"))),
               "lower_thirds": lts, "full": start == 0, "go_ahead": ga}
        if start == 0:
            got["quarters"] = {k: [b - a for a, b in zip([0] + v, v)] for k, v in qscores.items()}
        problems = check_payloads(ev)
        print(f"Dry run: {len(ev)} plays, {len(lts)} touchdown lower thirds, {len(problems)} payload problem(s).")
        for p in problems:
            print("  " + p)
        fails = report(truth_checks(got))
        sys.exit(1 if fails or problems else 0)

    bug_o, duel_o, pass_o, lt_o, panel_o = (find_actor(c) for c in ("CCFootballBug", "CCQBDuel", "CCPassChart", "CCLowerThird", "CCLeftPanel"))
    for o in (bug_o, duel_o, pass_o, lt_o, panel_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    for o in (duel_o, panel_o):   # the Rams' accent; the pass chart in its passer's team colour
        call(o, "SetTeamAccent", tc.accent(tc.FEATURED["rams"]))
    call(pass_o, "SetTeamAccent", tc.accent(rc.on_air(t["away"] if args.qb == "mahomes" else t["home"])))
    call(lt_o, "TakeOut", {})
    first = ev[0][0]
    call(bug_o, "UpdateFootballBug", ev[0][2])
    call(duel_o, "UpdateQBDuel", rc.duel_state(t, upto=first - 1))
    call(pass_o, "UpdatePassChart", rc.pass_state(t, args.qb, upto=first - 1))
    call(bug_o, "TakeIn", {})
    panel = lp.rams_state(t, first - 1)   # the touchdowns so far, one row added as each is scored
    call(panel_o, "UpdateLeftPanel", panel)
    call(panel_o, "TakeIn", {})
    card = None
    dwell = pacing.Dwell()

    lts, ga, qscores = [], None, {"KC": [], "LA": []}
    lt_off_at = None
    last_bug, last_quarter = None, t["plays"][first]["qtr"]
    t0 = time.monotonic()
    g0 = ev[0][1]
    held = 0.0  # real seconds of --hold so far
    try:
        for n_ev, (i, g, bug, duel, pas, lt, want_card) in enumerate(ev):
            due = t0 + (g - g0) / args.speed + held
            while True:
                now = time.monotonic()
                if lt_off_at and now >= lt_off_at and not camera_cue.peak_pending():
                    call(lt_o, "TakeOut", {})
                    lt_off_at = None
                wait = due - now
                if wait <= 0:
                    break
                time.sleep(min(wait, max(0.05, lt_off_at - now) if lt_off_at else wait, 0.25))
            p = t["plays"][i]
            if p["qtr"] != last_quarter and start == 0:
                qscores["KC"].append(int(read(bug_o, "ShownAwayScore"))); qscores["LA"].append(int(read(bug_o, "ShownHomeScore")))
                last_quarter = p["qtr"]
            if duel:
                call(duel_o, "UpdateQBDuel", duel)
            if pas:
                call(pass_o, "UpdatePassChart", pas)
            before = (read(bug_o, "ShownHomeScore"), read(bug_o, "ShownAwayScore")) if lt else None
            if bug != last_bug:
                call(bug_o, "UpdateFootballBug", bug)
                last_bug = bug
            if lp.rams_state(t, i) != panel:
                panel = lp.rams_state(t, i)
                call(panel_o, "UpdateLeftPanel", panel)
            if want_card != card and dwell.swap_ok(last=n_ev == len(ev) - 1):
                call(pass_o if want_card == "pass" else duel_o, "TakeIn", {})
                card = want_card
                dwell.took()
            if lt:
                call(lt_o, "UpdateLowerThird", lt)
                call(lt_o, "TakeIn", {})
                lt_off_at = time.monotonic() + LOWER_THIRD_SECONDS
                shown = (read(lt_o, "ShownHeadline"), read(lt_o, "ShownSubtitle"))
                lts.append(shown)
                if shown[0] == TRUTH["go_ahead"]["player"] and shown[1].startswith(f"{TRUTH['go_ahead']['yards']}-yd"):
                    if args.camera:
                        camera_cue.push(lt_o)
                    if args.hold > 0:
                        held += args.hold
                        lt_off_at = time.monotonic() + max(LOWER_THIRD_SECONDS, args.hold)
                    ga = {"clock_line": read(bug_o, "ShownClockLine"), "home_score": read(bug_o, "ShownHomeScore"),
                          "away_score": read(bug_o, "ShownAwayScore"), "home_before": before[0], "away_before": before[1]}
            print(describe(t, i, bug, lt), flush=True)
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    call(bug_o, "UpdateFootballBug", fbug)
    call(duel_o, "UpdateQBDuel", fduel)
    call(pass_o, "UpdatePassChart", fpass)
    call(duel_o, "TakeIn", {})
    if lt_off_at:
        time.sleep(max(0.0, lt_off_at - time.monotonic()))
        while camera_cue.peak_pending():
            time.sleep(0.1)
        call(lt_o, "TakeOut", {})
    if start == 0:
        qscores["KC"].append(int(read(bug_o, "ShownAwayScore"))); qscores["LA"].append(int(read(bug_o, "ShownHomeScore")))
    got = {"home_score": read(bug_o, "ShownHomeScore"), "away_score": read(bug_o, "ShownAwayScore"),
           "clock_line": read(bug_o, "ShownClockLine"), "away_line": read(duel_o, "ShownAwayLine"),
           "home_line": read(duel_o, "ShownHomeLine"), "home_note": read(duel_o, "ShownHomeNote"), "qb": args.qb,
           "pass_totals": read(pass_o, "ShownTotals"), "pass_noloc": read(pass_o, "ShownNoLocation"),
           "lower_thirds": lts, "full": start == 0, "go_ahead": ga}
    if start == 0:
        got["quarters"] = {k: [b - a for a, b in zip([0] + v, v)] for k, v in qscores.items()}
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if report(truth_checks(got)) else 0)


if __name__ == "__main__":
    main()
