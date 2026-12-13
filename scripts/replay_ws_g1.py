#!/usr/bin/env python3
"""Replay the Classic 2024 World Series Game 1 (Dodgers 6, Yankees 3, 10 innings) into the baseball bug, the pitch
sequence card, the spray chart and the lower third over Remote Control, then check the ground truth against what
the graphics show.

    scripts/replay_ws_g1.py --dry-run          # every update built and checked, nothing sent; run this first
    scripts/replay_ws_g1.py                    # 20x (about 8 minutes)
    scripts/replay_ws_g1.py --speed 5
    scripts/replay_ws_g1.py --jump             # from the bottom of the 10th: Freeman's walk-off grand slam

Pitch by pitch: the bug's count, outs, bases and score move after each pitch, and the pitch sequence card adds
the pitch (the at-bat's result with its last pitch). After a ball in play the spray chart takes the card slot
with that ball outlined (all balls so far, both teams); the pitch card comes back at the next at-bat. A steal
during an at-bat shows on the bug after the pitch it followed. Every run-scoring play gets a lower third built
only from that play's fields (batter, what it was, runs, the score; WALK-OFF and GRAND SLAM where the play's own
fields say so), tagged REPLAY, on air for 6 seconds.

Pace: Retrosheet has no times, so the replay uses a NOMINAL pace, never shown on air: a pitch every 15 s, 30 s
between at-bats, 2 minutes between half innings (about 2 h 40 min at 1x). A result is held 2 real seconds
before the spray chart comes in, at any speed.

At the end it reads the graphics back and checks the ground truth (scripts/verify_ws_g1.py): the final and
FINAL/10 from the bug, runs by inning (full replay), the slam on the pitch card (Freeman, Cortes, bases loaded,
two outs, first pitch, HOME RUN, 4 runs) and on the spray chart (outlined, zone 9D), the run-scoring lower thirds
and their runs adding up to the final. Prints PASS or FAIL (exit 0 / 1). Data: Retrosheet; its notice is on the
pitch card and the spray chart. Talks to 127.0.0.1:30010 only, calling allowlisted functions.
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
import verify_ws_g1 as vw  # noqa: E402
import ws_g1 as w  # noqa: E402

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
SPEEDS = pacing.SPEEDS
PITCH_SECONDS, BETWEEN_AT_BATS, BETWEEN_HALVES = 15, 30, 120  # nominal: the data has no times
RESULT_HOLD = 3.0  # real seconds between an in-play result and the spray chart
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
TRUTH = vw.TRUTH


# ---------- game ----------

def lower_third(t, i):
    """UpdateLowerThird parameters for the run-scoring play i, from that play's fields only."""
    p = t["plays"][i]
    plays = t["plays"]
    what = w.result_text(p).split(" · ")[0]
    runs = len(p["scored"])
    if p["kind"] == "HR" and runs == 4:
        what = "GRAND SLAM"
    if i == len(plays) - 1 and p["half"] == "bottom" and p["home_before"] <= p["away_before"] < p["home_after"]:
        what = "WALK-OFF " + what
    bat, other = ("away", "home") if p["half"] == "top" else ("home", "away")
    score = f"{w.on_air(t[bat])} {p[bat + '_after']}, {w.on_air(t[other])} {p[other + '_after']}"
    sub = f"{what} · {score}" if what == "GRAND SLAM" or what.endswith(" GRAND SLAM") else \
        f"{what} · {runs} RUN{'S' if runs > 1 else ''} · {score}"
    return {"Headline": t["players"][p["batter"]], "Subtitle": sub, "Tag": "REPLAY", "AccentColor": tc.bar(w.on_air(t[bat]))}


def moments(t, start):
    """[(game seconds, hold after in real seconds, {graphic: state}, card or None, what happened)] from the plate
    appearance holding event `start`. A moment's graphics: bug, pitch, spray, lt."""
    plays = t["plays"]
    out = []
    g = 0
    prev_half = None
    ends = [i for i, p in enumerate(plays) if p["pa_end"] and i >= start]
    for i in ends:
        group = w.pa_events(t, i)
        first = plays[group[0]]
        half = (first["inning"], first["half"])
        if prev_half is not None:
            g += BETWEEN_HALVES if half != prev_half else BETWEEN_AT_BATS
        prev_half = (plays[i]["inning"], plays[i]["half"])
        n = len(plays[i]["pitches"])
        who = t["players"][plays[i]["batter"]]
        side = f"{'TOP' if first['half'] == 'top' else 'BOT'} {first['inning']}"
        # Steps up: the at-bat's start, then each pitch (the pitch card always; the bug as it stands after it).
        out.append((g, 0.0, {"bug": w.bug_before(t, group[0], 1), "pitch": w.pitch_state(t, i, 0)}, "pitch",
                    f"{side}  {who} up"))
        for k in range(1, n + 1):
            g += PITCH_SECONDS
            states = {"pitch": w.pitch_state(t, i, k)}
            what = f"{side}  {who}  pitch {k}: {plays[i]['pitches'][k - 1]['code']}"
            mids = [m for m in group[:-1] if len(plays[m]["pitches"]) == k]
            if k == n:
                states["bug"] = w.bug_after(t, i)
                states["panel"] = lp.ws_state(t, i)
                what += f"  -> {states['pitch']['Result']}"
                if plays[i]["scored"]:
                    states["lt"] = lower_third(t, i)
                    states["lt_runs"] = len(plays[i]["scored"])
            else:
                states["bug"] = w.bug_before(t, next(e for e in group if len(plays[e]["pitches"]) >= k + 1), k + 1)
                what += "".join(f"  ({plays[m]['event']})" for m in mids)
            out.append((g, RESULT_HOLD if k == n and plays[i]["batted"] else 0.0, states, "pitch", what))
        if plays[i]["batted"]:
            out.append((g, 0.0, {"spray": w.spray_state(t, upto=i, latest=i)}, "spray", f"{side}  spray chart: {who}"))
    return out


def jump_start(t):
    """The first event of the bottom of the 10th."""
    s = TRUTH["slam"]
    return next(i for i, p in enumerate(t["plays"]) if (p["inning"], p["half"]) == (s["inning"], s["half"]))


# ---------- checks (dry run: on the states built; live: on what the graphics read back) ----------

def check_payloads(t, ms):
    problems = []
    for g, _, st, _, what in ms:
        pc = st.get("pitch")
        if pc and pc["Count"] != w.count_of(pc["Pitches"]):
            problems.append(f"{what}: pitch card count {pc['Count']}")
        sp = st.get("spray")
        if sp:
            res = [b.split("|")[1] for b in sp["Balls"]]
            if [sp["BIP"], sp["Singles"], sp["Doubles"], sp["Triples"], sp["HomeRuns"]] != \
                    [len(res), res.count("1B"), res.count("2B"), res.count("3B"), res.count("HR")]:
                problems.append(f"{what}: spray totals don't add up")
        lt = st.get("lt")
        if lt and (len(lt["Headline"]) > 32 or len(lt["Subtitle"]) > 56):
            problems.append(f"{what}: lower third too long: {lt['Headline']!r} / {lt['Subtitle']!r}")
    for i, p in enumerate(t["plays"]):  # the data's own count before the last pitch agrees with the card's rule
        if p["pa_end"] and p["pitches"] and len(p["count"]) == 2 and \
                w.count_of([x["code"] for x in p["pitches"][:-1]]) != f"{p['count'][0]}-{p['count'][1]}":
            problems.append(f"event {i}: count {p['count']} vs pitches")
    return problems


def truth_checks(t, got):
    """got: what the graphics showed (or, in a dry run, what was built). Yields (what, expected, got)."""
    f, s = TRUTH["final"], TRUTH["slam"]
    yield "final LAD (bug)", str(f["LAN"]), got["home_runs"]
    yield "final NYY (bug)", str(f["NYA"]), got["away_runs"]
    yield "bug status", f"FINAL/{TRUTH['innings']}", got["inning_line"]
    if got.get("innings"):
        away, home = vw.line_score(t)
        yield "NYY runs by inning (bug)", away, got["innings"]["away"]
        yield "LAD runs by inning (bug)", [x for x in home if x != "X"], got["innings"]["home"]
    yield "slam on the pitch card: batter", s["batter"], got["pc_batter"]
    yield "  ...pitcher", f"{s['pitcher']}|NYY", got["pc_pitcher"]
    yield "  ...situation", f"BOT {s['inning']} · {s['outs']} OUTS · BASES LOADED · NYY 3, LAD 2", got["pc_situation"]
    yield "  ...pitches (first pitch, in play, 0-0)", '["1|X|IN PLAY|0-0"]', got["pc_pitches"]
    yield "  ...result", f"HOME RUN · {s['runs']} RUNS SCORE", got["pc_result"]
    yield "  ...credit", t["source"]["credit"], got["pc_credit"]
    yield "slam on the spray chart (outlined)", f"{s['batter']}|HR|9D", got["sp_latest"]
    yield "spray chart: all 59 balls in play, both teams", "59|10|3|2|2|42", got["sp_counts"]
    yield "spray chart: no location", "0", got["sp_noloc"]
    lts = got["lower_thirds"]
    if got["full"]:
        yield "run-scoring lower thirds", 5, len(lts)
        yield "  ...their plays' runs add up to the final", f["LAN"] + f["NYA"], sum(got["lt_runs"])
    yield "slam lower third", True, bool(got.get("slam_lt"))
    if got.get("slam_lt"):
        h, sub = got["slam_lt"]
        yield "  ...headline", s["batter"], h
        yield "  ...subtitle", "WALK-OFF GRAND SLAM · LAD 6, NYY 3", sub
        yield "  ...bug on it", f"FINAL/{TRUTH['innings']} LAD 6 NYY 3", got["slam_bug"]
        yield "  ...LAD trailed before it (bug)", True, got["slam_trailed"]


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

def bug_line(b):
    if b["Status"]:
        return f"{b['Status']} {b['HomeName']} {b['HomeRuns']} {b['AwayName']} {b['AwayRuns']}"
    return ""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="nominal game seconds per real second (default 20)")
    ap.add_argument("--jump", action="store_true", help="start at the bottom of the 10th (Freeman's walk-off grand slam)")
    ap.add_argument("--hold", type=float, default=0.0, help="real seconds the pitch card holds on the grand slam (with FINAL/10 on the bug) before the spray chart")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()

    t = w.load()
    bad = [what for what, want, got in vw.checks(t) if want != got]
    if bad:
        sys.exit(f"The timeline fails its own ground-truth check ({', '.join(bad)}); run scripts/verify_ws_g1.py. Not replaying it.")
    start = jump_start(t) if args.jump else 0
    ms = moments(t, start)
    last_i = len(t["plays"]) - 1
    full = start == 0
    real = ms[-1][0] / args.speed + sum(m[1] for m in ms)
    pitches = sum(len(p["pitches"]) for i, p in enumerate(t["plays"]) if p["pa_end"] and i >= start)
    print(f"{t['game']}, {t['date']}, {t['site']}: {pitches} pitches from {ms[0][4].split('  ')[0]}, {args.speed}x (nominal pace), about {real / 60:.1f} min"
          + (" (dry run)" if args.dry_run else ""))
    # Before the first moment: the spray chart as it stood (all balls before the start), nothing outlined.
    spray0 = w.spray_state(t, upto=start - 1) if start else w.spray_state(t, upto=-1)

    if args.dry_run:
        lts, runs, slam_lt, slam_bug, trailed = [], [], None, "", None
        innings = {"away": [], "home": []}
        bug, sp, pc = None, spray0, None
        prev_half = None
        for g, _, st, _, what in ms:
            print(f"{g / 60:6.1f}'  {what}")
            if "bug" in st:
                b = st["bug"]
                half = (b["Inning"], b["Half"])
                if full and prev_half and half != prev_half and b["Half"] == "top":
                    innings["away"].append(int(b["AwayRuns"]) - sum(innings["away"]))
                    innings["home"].append(int(b["HomeRuns"]) - sum(innings["home"]))
                if st.get("lt") and st["lt"]["Headline"] == TRUTH["slam"]["batter"]:
                    trailed = int(bug["HomeRuns"]) < int(bug["AwayRuns"])
                prev_half = half if not b["Status"] else prev_half
                bug = b
            pc = st.get("pitch", pc)
            sp = st.get("spray", sp)
            if st.get("lt"):
                lts.append((st["lt"]["Headline"], st["lt"]["Subtitle"]))
                runs.append(st["lt_runs"])
                if st["lt"]["Headline"] == TRUTH["slam"]["batter"]:
                    slam_lt, slam_bug = lts[-1], bug_line(bug)
        if full:
            innings["away"].append(int(bug["AwayRuns"]) - sum(innings["away"]))
            innings["home"].append(int(bug["HomeRuns"]) - sum(innings["home"]))
        latest = next((x for x in sp["Balls"] if int(x.split("|")[5]) == sp["Latest"]), "")
        res = [x.split("|")[1] for x in sp["Balls"]]
        got = {"home_runs": bug["HomeRuns"], "away_runs": bug["AwayRuns"], "inning_line": bug["Status"],
               "pc_batter": pc["Batter"], "pc_pitcher": f"{pc['Pitcher']}|{pc['PitcherTeam']}", "pc_situation": pc["Situation"],
               "pc_pitches": json.dumps([f"{k + 1}|{c}|{'IN PLAY' if c == 'X' else c}|{w.count_of(pc['Pitches'][:k + 1])}"
                                          for k, c in enumerate(pc["Pitches"])]),
               "pc_result": pc["Result"], "pc_credit": pc["Credit"],
               "sp_latest": "|".join(latest.split("|")[i] for i in (0, 1, 4)),
               "sp_counts": f"{sp['BIP']}|{sp['Singles']}|{sp['Doubles']}|{sp['Triples']}|{sp['HomeRuns']}|{len(res) - sum(r in ('1B', '2B', '3B', 'HR') for r in res)}",
               "sp_noloc": str(sum(1 for x in sp["Balls"] if x.split("|")[2] == "")),
               "lower_thirds": lts, "lt_runs": runs, "full": full,
               "slam_lt": slam_lt, "slam_bug": slam_bug, "slam_trailed": trailed}
        if full:
            got["innings"] = innings
        problems = check_payloads(t, ms)
        print(f"Dry run: {len(ms)} updates, {len(lts)} run-scoring lower thirds, {len(problems)} payload problem(s).")
        for p in problems:
            print("  " + p)
        for h, s in lts:
            print(f"  lower third: {h} / {s}")
        fails = report(truth_checks(t, got))
        sys.exit(1 if fails or problems else 0)

    bug_o, pc_o, sp_o, lt_o, panel_o = (find_actor(c) for c in ("CCBaseballBug", "CCPitchSequence", "CCSprayChart", "CCLowerThird", "CCLeftPanel"))
    for o in (bug_o, pc_o, sp_o, lt_o, panel_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    for o in (pc_o, sp_o, panel_o):   # the Dodgers' accent
        call(o, "SetTeamAccent", tc.accent(tc.FEATURED["ws"]))
    call(lt_o, "TakeOut", {})
    call(sp_o, "UpdateSprayChart", spray0)
    call(bug_o, "UpdateBaseballBug", ms[0][2]["bug"])
    call(pc_o, "UpdatePitchSequence", ms[0][2]["pitch"])
    call(bug_o, "TakeIn", {})
    call(panel_o, "UpdateLeftPanel", lp.ws_state(t, start - 1))   # the line score, updated after each plate appearance
    call(panel_o, "TakeIn", {})
    card = None

    lts, runs, slam_lt, slam_bug, trailed = [], [], None, "", None
    innings = {"away": [], "home": []}
    lt_off_at = None
    last_line = read(bug_o, "ShownInningLine")
    t0 = time.monotonic()
    g0 = ms[0][0]
    held = 0.0
    try:
        dwell = pacing.Dwell()
        for n_ev, (g, hold, st, want_card, what) in enumerate(ms):
            due = t0 + (g - g0) / args.speed + held
            held += hold
            while True:
                now = time.monotonic()
                if lt_off_at and now >= lt_off_at and not camera_cue.peak_pending():
                    call(lt_o, "TakeOut", {})
                    lt_off_at = None
                wait = due - now
                if wait <= 0:
                    break
                time.sleep(min(wait, max(0.05, lt_off_at - now) if lt_off_at else wait, 0.25))
            if "pitch" in st:
                call(pc_o, "UpdatePitchSequence", st["pitch"])
            if "spray" in st:
                call(sp_o, "UpdateSprayChart", st["spray"])
            if "panel" in st:
                call(panel_o, "UpdateLeftPanel", st["panel"])
            if "bug" in st:
                before = (read(bug_o, "ShownHomeRuns"), read(bug_o, "ShownAwayRuns"))
                call(bug_o, "UpdateBaseballBug", st["bug"])
                line = read(bug_o, "ShownInningLine")
                if full and line != last_line and line.startswith("TOP"):
                    innings["away"].append(int(read(bug_o, "ShownAwayRuns")) - sum(innings["away"]))
                    innings["home"].append(int(read(bug_o, "ShownHomeRuns")) - sum(innings["home"]))
                last_line = line
            if want_card != card and dwell.swap_ok(last=n_ev == len(ms) - 1):
                call(pc_o if want_card == "pitch" else sp_o, "TakeIn", {})
                card = want_card
                dwell.took()
            if st.get("lt"):
                call(lt_o, "UpdateLowerThird", st["lt"])
                call(lt_o, "TakeIn", {})
                lt_off_at = time.monotonic() + LOWER_THIRD_SECONDS
                shown = (read(lt_o, "ShownHeadline"), read(lt_o, "ShownSubtitle"))
                lts.append(shown)
                runs.append(st["lt_runs"])
                if shown[0] == TRUTH["slam"]["batter"]:
                    if args.camera:
                        camera_cue.push(pc_o)
                    if args.hold > hold:
                        held += args.hold - hold   # this moment's own hold (RESULT_HOLD) is already counted
                        lt_off_at = time.monotonic() + max(LOWER_THIRD_SECONDS, args.hold)
                    slam_lt = shown
                    slam_bug = f"{read(bug_o, 'ShownInningLine')} {read(bug_o, 'ShownHome')} {read(bug_o, 'ShownHomeRuns')} " \
                               f"{read(bug_o, 'ShownAway')} {read(bug_o, 'ShownAwayRuns')}"
                    trailed = int(before[0]) < int(before[1])
            print(f"{g / 60:6.1f}'  {what}", flush=True)
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    if lt_off_at:
        time.sleep(max(0.0, lt_off_at - time.monotonic()))
        while camera_cue.peak_pending():
            time.sleep(0.1)
        call(lt_o, "TakeOut", {})
    if full:
        innings["away"].append(int(read(bug_o, "ShownAwayRuns")) - sum(innings["away"]))
        innings["home"].append(int(read(bug_o, "ShownHomeRuns")) - sum(innings["home"]))
    got = {"home_runs": read(bug_o, "ShownHomeRuns"), "away_runs": read(bug_o, "ShownAwayRuns"),
           "inning_line": read(bug_o, "ShownInningLine"),
           "pc_batter": read(pc_o, "ShownBatter"), "pc_pitcher": read(pc_o, "ShownPitcher"),
           "pc_situation": read(pc_o, "ShownSituation"), "pc_pitches": read(pc_o, "ShownPitches"),
           "pc_result": read(pc_o, "ShownResult"), "pc_credit": read(pc_o, "ShownCredit"),
           "sp_latest": read(sp_o, "ShownLatestBall"), "sp_counts": read(sp_o, "ShownCounts"),
           "sp_noloc": read(sp_o, "ShownNoLocation"),
           "lower_thirds": lts, "lt_runs": runs, "full": full,
           "slam_lt": slam_lt, "slam_bug": slam_bug, "slam_trailed": trailed}
    if full:
        got["innings"] = innings
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if report(truth_checks(t, got)) else 0)


if __name__ == "__main__":
    main()
