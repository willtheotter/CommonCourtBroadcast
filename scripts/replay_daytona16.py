#!/usr/bin/env python3
"""Replay the Classic 2016 Daytona 500 (Hamlin over Truex by 0.010 s) into the leader tower, the lower third and
the photo finish card over Remote Control, then check the ground truth against what the graphics show.

    scripts/replay_daytona16.py --dry-run          # every update built and checked, nothing sent; run this first
    scripts/replay_daytona16.py                    # 20x (about 9.5 minutes)
    scripts/replay_daytona16.py --speed 5
    scripts/replay_daytona16.py --jump             # from lap 199 (Kenseth leading): the last lap and the finish

Lap by lap: the tower is on air the whole race (it carries the credit) showing laps led so far, the leader of the
lap outlined, and the lead changes. Each lead change gets a lower third built only from the lap-leader table
(driver; TAKES THE LEAD · LAP n · LEAD CHANGE k), tagged REPLAY, on air 5 s or until the next one. The data has
the leader of each lap, not the running order, so nothing else is shown during the race; it has the number of
cautions but not when they ran, so cautions aren't shown.

At the flag the tower switches to the official finish (LEADER, +0.010, blank where the data has no gap, +N LAPS)
and pages through all 40 (4 s a page) and back to page 1; 2 s after the flag the photo finish card comes in.

Pace: the data has no lap times, only the time of race (3 h 10 min 25 s), so every lap takes the same NOMINAL
11425 / 200 = 57.1 s; no time is shown on air.

At the end it reads the graphics back and checks the ground truth (scripts/verify_daytona16.py): the tower on lap
200 (Hamlin outlined, 95 laps led) and at the finish (FINAL, LEADER, +0.010, Busch 3rd, Harvick 4th, 20 lead
changes), the photo finish (0.010 SECONDS, the top 4, HAMLIN LED 95 OF 200 LAPS) and the lead-change lower thirds
(all 20 in a full replay; the last is Hamlin on lap 200). Gaps behind second aren't in the data: listed as not
checked. Prints PASS or FAIL (exit 0 / 1). Data: Wikipedia, CC BY-SA 4.0; the credit is on the tower and the card.
Talks to 127.0.0.1:30010 only, calling allowlisted functions.
"""
import argparse
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pacing  # noqa: E402
sys.dont_write_bytecode = True
import camera_cue  # noqa: E402
import daytona16 as d  # noqa: E402
import verify_daytona16 as vd  # noqa: E402

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
SPEEDS = pacing.SPEEDS
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
CARD_AFTER_FLAG = 4.0     # real seconds: the first page change after the flag
FLIGHT_SECONDS = 3.0      # real seconds: the card comes in (0.8 s), the top four fly into it (1.4 s), the tower goes
PAGE_SECONDS = 9.0        # real seconds
TRUTH = vd.TRUTH


# ---------- race ----------

def lap_seconds(t):
    """Nominal: the time of race over the laps (the data has no lap times)."""
    m = re.fullmatch(r"(\d+) hours?, (\d+) minutes?, (\d+) seconds?", t["time_of_race"])
    if not m:
        sys.exit(f"Time of race {t['time_of_race']!r} isn't 'h hours, m minutes, s seconds'.")
    h, mi, s = map(int, m.groups())
    return (h * 3600 + mi * 60 + s) / t["distance_laps"]


def lower_third(t, run_index):
    r = t["leader_runs"][run_index]
    return {"Headline": r["driver"], "Subtitle": f"TAKES THE LEAD · LAP {r['first']} · LEAD CHANGE {run_index}",
            "Tag": "REPLAY", "AccentColor": ""}


def moments(t, start_lap):
    """[(game seconds, tower state, lower third or None, what)] for each lap from start_lap."""
    pace = lap_seconds(t)
    starts = {r["first"]: k for k, r in enumerate(t["leader_runs"])}
    out = []
    for lap in range(start_lap, t["distance_laps"] + 1):
        k = starts.get(lap)
        lt = lower_third(t, k) if k else None
        what = f"lap {lap:>3}  leader {d.leader(t, lap)}" + (f"  LEAD CHANGE {k}" if lt else "")
        out.append(((lap - start_lap) * pace, d.tower_led(t, lap), lt, what))
    return out


def tower_rows_drawn(state):
    """What the tower draws for page 0 of a state (dry run: the same rules as the actor)."""
    rows = []
    for row in state["Rows"][:10]:
        pos, car, driver, gap, down, led = row.split("|")
        if state["Mode"] == "LED":
            n = int(led)
            interval = f"{n} LAP{'' if n == 1 else 'S'}"
        else:
            n = int(down or 0)
            interval = "LEADER" if pos == "1" else f"+{n} LAP{'' if n == 1 else 'S'}" if n else f"+{gap}" if gap else ""
        rows.append(f"{pos}|{car}|{driver.upper()}|{interval}")
    return rows


def finish_rows_drawn(state):
    out = []
    for i, row in enumerate(state["Rows"]):
        pos, car, driver, gap, led = row.split("|")
        out.append(f"{pos}|{car}|{driver.upper()}|{'WINNER' if i == 0 else ('+' + gap if gap else '')}|{int(led or 0)}")
    return out


# ---------- checks ----------

def check_payloads(t, ms):
    problems = []
    for _, tower, lt, what in ms:
        if sum(int(r.split("|")[5]) for r in tower["Rows"]) != tower["Lap"]:
            problems.append(f"{what}: laps led don't add up to the lap")
        if lt and (len(lt["Headline"]) > 32 or len(lt["Subtitle"]) > 56):
            problems.append(f"{what}: lower third too long: {lt['Subtitle']!r}")
    return problems


def truth_checks(got):
    top = TRUTH["top4"]
    w = top[0][0]
    yield "tower on lap 200: kicker", "LAP 200/200 · LAPS LED", got["lap200_kicker"]
    yield "  ...leader outlined", top[0][1], got["lap200_highlight"]
    yield "  ...most laps led", f"1|{top[0][1]}|{w.upper()}|{TRUTH['winner_led']} LAPS", got["lap200_first"]
    yield "tower at the finish: kicker", "FINAL · RUNNING ORDER", got["final_kicker"]
    yield "  ...top 4", [f"1|{top[0][1]}|{top[0][0].upper()}|LEADER", f"2|{top[1][1]}|{top[1][0].upper()}|+{TRUTH['margin']}",
                         f"3|{top[2][1]}|{top[2][0].upper()}|", f"4|{top[3][1]}|{top[3][0].upper()}|"], got["final_top4"]
    yield "  ...lead changes", TRUTH["lead_changes"], got["final_lead_changes"]
    yield "photo finish: margin", f"{TRUTH['margin']} SECONDS", got["pf_margin"]
    yield "  ...top 4 in order", [f"{i + 1}|{c}|{n.upper()}" for i, (n, c) in enumerate(top)], got["pf_order"]
    yield "  ...stat line", f"{w.split()[-1].upper()} LED {TRUTH['winner_led']} OF {TRUTH['laps']} LAPS · " \
                            f"{TRUTH['lead_changes']} LEAD CHANGES", got["pf_stat"]
    if got["full"]:
        yield "lead-change lower thirds", TRUTH["lead_changes"], len(got["lower_thirds"])
    yield "last lower third", (w, f"TAKES THE LEAD · LAP {TRUTH['laps']} · LEAD CHANGE {TRUTH['lead_changes']}"), \
        got["lower_thirds"][-1] if got["lower_thirds"] else None


def report(checks):
    fails = 0
    for what, want, got in checks:
        ok = want == got
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got}" + ("" if ok else f" (expected {want})"))
    for what, value in TRUTH["not_in_source"].items():
        print(f"  not checked, not in the source: {what} ({value})")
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


def read_list(obj, prop):
    return json.loads(read(obj, prop))


# ---------- main ----------

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="nominal race seconds per real second (default 20)")
    ap.add_argument("--jump", action="store_true", help="start at lap 199: the last lap and the finish")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()

    t = d.load()
    bad = [what for what, want, got in vd.checks(t) if want != got]
    if bad:
        sys.exit(f"The results fail their own ground-truth check ({', '.join(bad)}); run scripts/verify_daytona16.py. Not replaying it.")
    start = t["distance_laps"] - 1 if args.jump else 1
    ms = moments(t, start)
    final_pages = [d.tower_final(t, p) for p in range(4)]
    pf = d.finish(t)
    full = start == 1
    pace = lap_seconds(t)
    real = ms[-1][0] / args.speed + pace / args.speed + CARD_AFTER_FLAG + PAGE_SECONDS * 3 + FLIGHT_SECONDS
    print(f"{t['race']}, {t['date']}, {t['track']}: laps {start}-{t['distance_laps']}, {args.speed}x "
          f"(nominal {pace:.1f} s a lap), about {real / 60:.1f} min" + (" (dry run)" if args.dry_run else ""))

    if args.dry_run:
        lts = []
        for g, tower, lt, what in ms:
            print(f"{g / 60:6.1f}'  {what}")
            if lt:
                lts.append((lt["Headline"], lt["Subtitle"]))
        last = ms[-1][1]
        got = {"lap200_kicker": f"LAP {last['Lap']}/{last['Laps']} · LAPS LED", "lap200_highlight": last["Highlight"],
               "lap200_first": tower_rows_drawn(last)[0],
               "final_kicker": "FINAL · RUNNING ORDER" if final_pages[0]["Lap"] == final_pages[0]["Laps"] else "?",
               "final_top4": tower_rows_drawn(final_pages[0])[:4], "final_lead_changes": final_pages[0]["LeadChanges"],
               "pf_margin": f"{pf['Margin']} SECONDS", "pf_order": ["|".join(r.split("|")[:3]) for r in finish_rows_drawn(pf)],
               "pf_stat": f"{pf['Rows'][0].split('|')[2].split()[-1].upper()} LED {pf['Rows'][0].split('|')[4]} OF "
                          f"{pf['Laps']} LAPS · {pf['LeadChanges']} LEAD CHANGES",
               "lower_thirds": lts, "full": full}
        problems = check_payloads(t, ms)
        print(f"Dry run: {len(ms)} laps, {len(lts)} lead-change lower thirds, {len(problems)} payload problem(s).")
        for p in problems:
            print("  " + p)
        sys.exit(1 if report(truth_checks(got)) or problems else 0)

    tower_o, lt_o, pf_o = (find_actor(c) for c in ("CCLeaderTower", "CCLowerThird", "CCPhotoFinish"))
    for o in (tower_o, lt_o, pf_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    call(lt_o, "TakeOut", {})
    call(pf_o, "TakeOut", {})
    call(pf_o, "UpdatePhotoFinish", pf)
    call(tower_o, "UpdateLeaderTower", ms[0][1])
    call(tower_o, "TakeIn", {})

    lts = []
    lt_off_at = None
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

    try:
        for g, tower, lt, what in ms:
            wait_until(t0 + g / args.speed)
            call(tower_o, "UpdateLeaderTower", tower)
            if lt:
                call(lt_o, "UpdateLowerThird", lt)
                call(lt_o, "TakeIn", {})
                lt_off_at = time.monotonic() + LOWER_THIRD_SECONDS
                lts.append((read(lt_o, "ShownHeadline"), read(lt_o, "ShownSubtitle")))
            print(f"{g / 60:6.1f}'  {what}", flush=True)
        got = {"lap200_kicker": read(tower_o, "ShownKicker"), "lap200_highlight": read(tower_o, "ShownHighlight"),
               "lap200_first": read_list(tower_o, "ShownRows")[0]}
        flag = t0 + (ms[-1][0] + pace) / args.speed
        wait_until(flag)
        call(tower_o, "UpdateLeaderTower", final_pages[0])
        print(f"{(ms[-1][0] + pace) / 60:6.1f}'  FLAG: the official finish on the tower", flush=True)
        got.update(final_kicker=read(tower_o, "ShownKicker"), final_top4=read_list(tower_o, "ShownRows")[:4],
                   final_lead_changes=int(read(tower_o, "ShownLeadChanges")))
        # The tower pages through all 40 and back to page 1, then its top four fly into the photo finish card
        # (LeaderTower.Transform("Finish"): the card comes in, the rows land in it, the tower goes out).
        nxt = flag + CARD_AFTER_FLAG
        for p in (1, 2, 3, 0):
            wait_until(nxt)
            call(tower_o, "UpdateLeaderTower", final_pages[p])
            print(f"         tower page {p + 1}", flush=True)
            nxt = time.monotonic() + PAGE_SECONDS
        call(tower_o, "Transform", {"View": "Finish"})
        print("         the top four fly into the photo finish card; the tower goes out", flush=True)
        wait_until(time.monotonic() + FLIGHT_SECONDS)
        if read(tower_o, "CurrentView") != "Flown":
            print("         the flight was refused (see the editor log); the card comes in on its own", flush=True)
            call(tower_o, "TakeOut", {})
            call(pf_o, "TakeIn", {})
        if args.camera:
            camera_cue.push(pf_o)
        if lt_off_at:
            while lt_off_at:   # a held lower third stays on until its peak check ends
                wait_until(lt_off_at)
                time.sleep(0.05)
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    got.update(pf_margin=read(pf_o, "ShownMargin"),
               pf_order=["|".join(r.split("|")[:3]) for r in read_list(pf_o, "ShownRows")],
               pf_stat=read(pf_o, "ShownStat"), lower_thirds=lts, full=full)
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if report(truth_checks(got)) else 0)


if __name__ == "__main__":
    main()
