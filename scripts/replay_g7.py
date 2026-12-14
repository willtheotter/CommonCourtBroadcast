#!/usr/bin/env python3
"""Replay the Classic 2016 NBA Finals Game 7 (Cavaliers 93, Warriors 89) into the score bug, the lower third and the
stat card over Remote Control, then check the ground truth against what the graphics show.

    scripts/replay_g7.py --dry-run              # every update built and checked, nothing sent; run this first
    scripts/replay_g7.py                        # 20x (about 40 s)
    scripts/replay_g7.py --speed 5 --hold 7     # as in the demo (about 1 minute)

Facts only, no play-by-play (docs/G7.md): the source states the quarter scores, the tie at 89 with 1:56 and 1:50
left, 92-89 with 53 s left, 93-89 with 10.6 s left, and the final. So the bug shows exactly those, in order:

  - the opener lower third, NBA FINALS GAME 7 with the credit (REPLAY), 5 s;
  - the bug through the end of the 1st (23-22), the half (42-49) and the end of the 3rd (75-76), 3 s each;
  - the 4th: tied at 89 with 1:56 left, THE BLOCK (1:50), THE SHOT (0:53, 92-89), THE STOP (Love's stop on Curry;
    the source gives no time, so the bug keeps 0:53), the free throw (10.6, 93-89), FINAL;
  - at FINAL the stat card (scoring by quarter and the final) and James' line on the lower third.

With --last5, after THE SHOT's hold the right card shows both teams' shots in the last 5:00 (scripts/g7_last5.py,
ESPN play-by-play), built shot by shot up to THE SHOT; the free throw adds the plays up to it, FINAL the rest, then
the chart makes way for the stat card. --check-name runs a frame check (scripts/check_frame.sh) on the built chart.

The 4th-quarter moments are spaced by their game clock at --speed (at least 4 s apart); the bug's clock shows
the last time the source states and doesn't run in between. Lower thirds are on 5 s, or --hold seconds for THE
BLOCK and THE SHOT, where the replay also pauses. At the end it reads the graphics back and checks the ground
truth (scripts/verify_g7.py). Prints PASS or FAIL (exit 0 / 1). Talks to 127.0.0.1:30010 only, calling allowlisted
functions.
"""
import argparse
import json
import os
import subprocess
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pacing  # noqa: E402
sys.dont_write_bytecode = True
import g7  # noqa: E402
import camera_cue  # noqa: E402
import verify_g7 as vg  # noqa: E402
import left_panel as lp  # noqa: E402
import g7_last5  # noqa: E402
import team_colors as tc  # noqa: E402

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
SPEEDS = pacing.SPEEDS
OPENER_SECONDS = 6.5
QUARTER_SECONDS = 6.0
MIN_GAP = 4.0
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
HELD = ("THE BLOCK", "THE SHOT")
LAST5_STEP = 0.4    # seconds between the chart's shots as it builds
LAST5_IN = 1.5      # the chart's TakeIn, before the first shot


def last5_seconds(hold):
    """Real seconds the chart takes after THE SHOT's hold: in, built shot by shot, then held."""
    n = len(g7_last5.payload_until(g7_last5.until_clock(53))["Shots"])
    return LAST5_IN + LAST5_STEP * n + max(hold, pacing.LOWER_THIRD_SECONDS)


def schedule(ms, speed, hold, last5=False):
    """Real seconds from the start for each moment, and how long its lower third stays on."""
    out, t, last_clock = [], 0.0, None
    for clock, name, b, lt, c in ms:
        if name == "opener":
            out.append((0.0, OPENER_SECONDS))
            t = OPENER_SECONDS + 1.0
            continue
        if clock is None:
            out.append((t, 0.0))
            t += QUARTER_SECONDS
            continue
        if last_clock is not None:
            t += max(MIN_GAP, (last_clock - clock) / speed)
        last_clock = clock
        on = max(LOWER_THIRD_SECONDS, hold) if name in HELD else LOWER_THIRD_SECONDS
        out.append((t, on if lt else 0.0))
        if name in HELD and hold > 0:
            t += hold
        if last5 and name == "THE SHOT":
            t += last5_seconds(hold)
    return out


def truth_checks(t, got):
    fx = t["facts"]
    last5 = [] if "last5_shot" not in got else [
        ("last 5:00 chart after THE SHOT", g7_last5.payload_until(g7_last5.until_clock(53))["Teams"], got["last5_shot"]),
        ("last 5:00 chart at FINAL", g7_last5.payload()["Teams"], got["last5_final"]),
    ]
    return last5 + [
        ("final on the bug (CLE-GSW)", (str(fx["final"]["away"]), str(fx["final"]["home"])), (got["away"], got["home"])),
        ("bug status", "FINAL", got["status"]),
        ("bug teams", ("CLE", "GSW"), (got["away_name"], got["home_name"])),
        ("the block lower third", ("THE BLOCK", "LEBRON JAMES ON ANDRE IGUODALA · 1:50 · TIED 89–89"), got["lts"].get("THE BLOCK")),
        ("  ...bug on it", ("89", "89", "1:50"), got["bug_at"].get("THE BLOCK")),
        ("the shot lower third", ("THE SHOT", "KYRIE IRVING THREE OVER STEPHEN CURRY · 0:53 · CLE 92–89"), got["lts"].get("THE SHOT")),
        ("  ...bug on it", ("92", "89", "0:53"), got["bug_at"].get("THE SHOT")),
        ("the stop lower third", ("THE STOP", "LOVE FORCES A CURRY MISS · NO GSW BASKET IN FINAL 4:39"), got["lts"].get("THE STOP")),
        ("free throw on the bug", ("93", "89", "10.6"), got["bug_at"].get("free throw, 10.6")),
        ("stat card", g7.card(t)["Stats"], got["card"]),
        ("James' line", ("LEBRON JAMES", "27 PTS · 11 REB · 11 AST · CLE WINS THE SERIES 4–3"), got["lts"].get("LEBRON JAMES")),
    ]


def report(checks):
    fails = 0
    for what, want, got in checks:
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    print("  not shown, not in the source: the score when Thompson tied it at 4:39, the time of Love's stop")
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

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="game seconds per real second in the 4th (default 20)")
    ap.add_argument("--hold", type=float, default=0.0, help="real seconds to pause on THE BLOCK and THE SHOT, their lower thirds up")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--last5", action="store_true", help="both teams' last-5:00 shots on the right card after THE SHOT")
    ap.add_argument("--check-name", default="", help="with --last5: frame-check the built chart as Saved/CCChecks/<name>.png")
    ap.add_argument("--ticker", default="", help="with --check-name: the ticker's object path, if it is on air")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()

    t = g7.load()
    bad = [what for what, want, got in vg.checks(t) if want != got]
    if bad:
        sys.exit(f"The facts fail their own ground-truth check ({', '.join(bad)}); run scripts/verify_g7.py. Not replaying it.")
    ms = g7.moments(t)
    when = schedule(ms, args.speed, args.hold, args.last5)
    end = max(at + on for at, on in when)
    print(f"{t['game']}, {t['date']}, {t['venue']}: {len(ms)} moments, {args.speed}x, hold {args.hold:g} s, "
          f"about {end:.0f} s" + (" (dry run)" if args.dry_run else ""))

    if args.dry_run:
        got = {"lts": {}, "bug_at": {}, "card": None}
        last = None
        for (clock, name, b, lt, c), (at, on) in zip(ms, when):
            last = b or last
            if lt:
                got["lts"][lt["Headline"]] = (lt["Headline"], lt["Subtitle"])
            got["bug_at"][name] = (last["AwayScore"], last["HomeScore"], last["Clock"]) if last else None
            if c:
                got["card"] = g7.card(t)["Stats"]
            print(f"  {at:5.1f}s  {name}" + (f"  (lower third {on:g} s)" if lt else ""))
            if args.last5 and name == "THE SHOT":
                p = g7_last5.payload_until(g7_last5.until_clock(clock))
                got["last5_shot"] = p["Teams"]
                print(f"  {at + args.hold:5.1f}s  last 5:00 chart in, {len(p['Shots'])} shots to THE SHOT: {' / '.join(p['Teams'])}")
            if args.last5 and c:
                got["last5_final"] = g7_last5.payload()["Teams"]
        got.update(away=last["AwayScore"], home=last["HomeScore"], status=last["Status"], away_name=last["Away"], home_name=last["Home"])
        print("Ground truth, from the payloads:")
        sys.exit(1 if report(truth_checks(t, got)) else 0)

    bug_o = find_actor("CCScoreBug_1") if put("/remote/object/describe", {"ObjectPath": f"{LEVEL_PREFIX}.CCScoreBug_1"})[0] == 200 else find_actor("CCScoreBug")
    lt_o, card_o, panel_o = find_actor("CCLowerThird"), find_actor("CCStatCard"), find_actor("CCLeftPanel")
    chart_o = find_actor("CCShotChart") if args.last5 else None
    for o in (bug_o, lt_o, card_o, panel_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    for o in (card_o, panel_o):   # the Cleveland accent on the card and the panel; both teams' stripes on the bug
        call(o, "SetTeamAccent", tc.accent(tc.FEATURED["g7"]))
    call(bug_o, "SetTeamColors", {"AwayColor": tc.bar(t["away"]["short"]), "HomeColor": tc.bar(t["home"]["short"])})
    call(lt_o, "TakeOut", {})
    call(card_o, "TakeOut", {})
    call(card_o, "UpdateStatCard", g7.card(t))   # loaded off air, taken in at FINAL
    call(panel_o, "UpdateLeftPanel", lp.g7_state(t, ms[0][1]))   # key moments, in with the bug, filling in

    got = {"lts": {}, "bug_at": {}, "card": None}
    lt_off_at = None
    bug_in = False
    t0 = time.monotonic()

    def wait_until(due):
        nonlocal lt_off_at
        while True:
            now = time.monotonic()
            if lt_off_at and now >= lt_off_at and not camera_cue.peak_pending():
                call(lt_o, "TakeOut", {})
                lt_off_at = None
            if now >= due:
                return
            time.sleep(min(due - now, max(0.05, lt_off_at - now) if lt_off_at else due - now, 0.25))

    def pause(seconds):
        wait_until(time.monotonic() + seconds)

    def chart_update(p):
        call(chart_o, "UpdateTeamShotChart", p)
        return json.loads(read(chart_o, "ShownTeams"))

    def last5_in(clock):
        """The chart on the right card after THE SHOT: in, then built shot by shot up to it, then checked."""
        upto = g7_last5.payload_until(g7_last5.until_clock(clock))
        while camera_cue.peak_pending():   # THE SHOT's peak frame first: it never catches the chart staging in
            time.sleep(0.05)
        call(chart_o, "SetDataDelayed", {"bDelayed": False})
        chart_update(g7_last5.payload_until(0))
        call(chart_o, "TakeIn", {})
        pause(LAST5_IN)
        for shot in upto["Shots"]:
            chart_update(g7_last5.payload_until(int(shot.split("|")[4])))
            pause(LAST5_STEP)
        got["last5_shot"] = chart_update(upto)
        print(f"  {time.monotonic() - t0:5.1f}s  last 5:00 chart, {len(upto['Shots'])} shots to THE SHOT: {' / '.join(got['last5_shot'])}", flush=True)
        if args.check_name:
            pause(1.2)   # a settled frame
            on_air = [bug_o, chart_o, panel_o] + ([args.ticker] if args.ticker else [])
            r = subprocess.run(["bash", os.path.join(HERE, "check_frame.sh"), args.check_name, *on_air], capture_output=True, text=True)
            print("\n".join(l for l in r.stdout.splitlines() if "INFO frame" not in l), flush=True)
            if r.returncode != 0:
                sys.exit(f"Checkpoint {args.check_name} failed (Saved/CCChecks/{args.check_name}.png).")

    try:
        for (clock, name, b, lt, c), (at, on) in zip(ms, when):
            wait_until(t0 + at)
            if b:
                call(bug_o, "UpdateScoreBug", b)
                if not bug_in:
                    call(bug_o, "TakeIn", {})
                    call(panel_o, "TakeIn", {})
                    bug_in = True
            if args.last5 and name == "free throw, 10.6":
                chart_update(g7_last5.payload_until(g7_last5.until_clock(clock)))
            if c and args.last5:
                got["last5_final"] = chart_update(g7_last5.payload_until(10 ** 9))
                call(chart_o, "TakeOut", {})
                pause(0.8)   # the chart's out before the stat card takes its place
            if c:
                call(card_o, "TakeIn", {})
                got["card"] = json.loads(read(card_o, "ShownStats"))
            if lt:
                call(lt_o, "UpdateLowerThird", lt)
                call(lt_o, "TakeIn", {})
                lt_off_at = time.monotonic() + on
                got["lts"][lt["Headline"]] = (read(lt_o, "ShownHeadline"), read(lt_o, "ShownSubtitle"))
                if args.camera and name in HELD:
                    camera_cue.push(lt_o)
            if name in ("THE BLOCK", "THE SHOT", "THE STOP", "final"):
                call(panel_o, "UpdateLeftPanel", lp.g7_state(t, name))
            got["bug_at"][name] = (read(bug_o, "AwayScoreValue"), read(bug_o, "HomeScoreValue"), read(bug_o, "ClockValue")) if bug_in else None
            print(f"  {time.monotonic() - t0:5.1f}s  {name}", flush=True)
            if args.last5 and name == "THE SHOT":
                wait_until(t0 + at + args.hold)
                last5_in(clock)
        if lt_off_at:
            while lt_off_at:   # a held lower third stays on until its peak check ends
                wait_until(lt_off_at)
                time.sleep(0.05)
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    got.update(away=read(bug_o, "AwayScoreValue"), home=read(bug_o, "HomeScoreValue"), status=read(bug_o, "StatusValue"),
               away_name=read(bug_o, "AwayValue"), home_name=read(bug_o, "HomeValue"))
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if report(truth_checks(t, got)) else 0)


if __name__ == "__main__":
    main()
