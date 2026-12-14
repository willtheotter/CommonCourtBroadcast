#!/usr/bin/env python3
"""Replay Kobe Bryant's 81 (Lakers 122, Raptors 104, Jan 22, 2006) into the CC Shot Chart over Remote Control.

    scripts/replay_shotchart.py                 # 20x (about 2.5 minutes for the game)
    scripts/replay_shotchart.py --speed 5       # 1, 2, 3, 5 or 20
    scripts/replay_shotchart.py --from 3        # start at the 3rd quarter (earlier shots appear at once)
    scripts/replay_shotchart.py --dry-run       # every event through the payload builder and the printout; no Unreal
    scripts/replay_shotchart.py --payload-fga 6 # print the UpdateShotChart parameters after 6 attempts (tests)
    scripts/replay_shotchart.py --payload-period 2

Data: the processed timeline in the common-court web app, read in place and never copied
(ESPN play-by-play under Disney's terms: personal, non-commercial use). Override the path with
KOBE81_JSON. Talks to 127.0.0.1:30010 only, calling the allowlisted UpdateShotChart, SetDataDelayed
and TakeIn on the placed CCShotChart actor (or OBJECT_PATH). The REPLAY tag is part of the actor and
is always on.
"""
import argparse
import json
import os
import sys
import time
import urllib.error
import urllib.request

DEFAULT_JSON = os.path.expanduser("~/WebStorm/common-court/src/features/broadcast/classics/kobe81.json")
RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
SPEEDS = (1, 2, 3, 4, 5, 8, 10, 20)

# Box score (official): what the full replay must add up to. common-court's kobe81.truth.ts holds the same.
FINAL = {"FG": "28-46", "ThreePT": "7-13", "FT": "18-20"}
FINAL_PTS = 81


def load_timeline():
    path = os.environ.get("KOBE81_JSON", DEFAULT_JSON)
    try:
        with open(path, encoding="utf-8") as f:
            timeline = json.load(f)
    except OSError as e:
        sys.exit(f"Can't read the Kobe's 81 timeline at {path} ({e.strerror}). Set KOBE81_JSON to its path.")
    events = [e for e in timeline["events"] if e["kind"] in ("fg", "ft")]
    if not events or any(e["kind"] == "fg" and not {"x", "y", "made", "value", "seq"} <= e.keys() for e in events):
        sys.exit(f"{path} doesn't look like the Kobe's 81 timeline (no field-goal events with x, y, made, value, seq).")
    if state(timeline, events)["FG"] != FINAL["FG"]:
        sys.exit(f"{path}: the timeline no longer adds up to the box score ({FINAL}); not replaying it.")
    return timeline, events


def made_att(items):
    return f"{sum(1 for i in items if i['made'])}-{len(items)}"


def state(timeline, played):
    """UpdateShotChart parameters after the given player events (field goals and free throws)."""
    fga = [e for e in played if e["kind"] == "fg"]
    fta = [e for e in played if e["kind"] == "ft"]
    return {
        "Player": timeline["player"]["name"],
        "Shots": [f"{e['x']}|{e['y']}|{1 if e['made'] else 0}|{e['value']}|{e['seq']}" for e in fga],
        "Latest": fga[-1]["seq"] if fga else 0,
        "FG": made_att(fga),
        "ThreePT": made_att([e for e in fga if e["value"] == 3]),
        "FT": made_att(fta),
    }


def put(route, body):
    req = urllib.request.Request(RC + route, data=json.dumps(body).encode(), method="PUT",
                                 headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, resp.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()
    except urllib.error.URLError:
        sys.exit("Remote Control is not answering on 127.0.0.1:30010. Is Unreal open?")


def find_actor():
    if os.environ.get("OBJECT_PATH"):
        return os.environ["OBJECT_PATH"]
    for name in ["CCShotChart"] + [f"CCShotChart_{i}" for i in range(10)]:
        path = f"{LEVEL_PREFIX}.{name}"
        if put("/remote/object/describe", {"ObjectPath": path})[0] == 200:
            return path
    sys.exit("No CCShotChart actor found in level Main. Place one (docs/SHOTCHART.md) or set OBJECT_PATH.")


def call(obj, function, params):
    code, body = put("/remote/object/call", {"ObjectPath": obj, "FunctionName": function,
                                             "Parameters": params, "GenerateTransaction": False})
    if code != 200:
        sys.exit(f"{function} failed: HTTP {code} {body.strip()}\n"
                 "Check the allowlist rows in docs/SHOTCHART.md.")
    if function == "TakeIn":
        # A refused TakeIn (overlap, facing away) still answers 200: read what it did.
        code, body = put("/remote/object/property", {"ObjectPath": obj, "PropertyName": "LastTakeIn", "Access": "READ_ACCESS"})
        last = json.loads(body).get("LastTakeIn", "") if code == 200 else f"unreadable (HTTP {code})"
        if not last.startswith("on air"):
            sys.exit(f"TakeIn on {obj.rsplit('.', 1)[-1]}: {last} (see the editor log).")


def points(s):
    """Points from the counters: 2 per field goal, 1 more per three, 1 per free throw."""
    fg, tp, ft = (int(s[k].split("-")[0]) for k in ("FG", "ThreePT", "FT"))
    return 2 * fg + tp + ft


def final_line(s):
    ok = all(s[k] == v for k, v in FINAL.items()) and points(s) == FINAL_PTS
    return ok, (f"Final: FG {s['FG']}, 3PT {s['ThreePT']}, FT {s['FT']}, {points(s)} pts  "
                f"({'matches' if ok else 'DOES NOT MATCH'} the box score {FINAL['FG']}, {FINAL['ThreePT']}, {FINAL['FT']}, {FINAL_PTS} pts)")


def check_shots(s):
    """The same rules UpdateShotChart applies, so a bad payload shows up here and not on air. Returns problems."""
    problems, seen = [], set()
    for item in s["Shots"]:
        x, y, made, value, seq = item.split("|")
        if not (0 <= float(x) <= 50 and -5.25 <= float(y) <= 41.75):
            problems.append(f"shot {item} is off the half court")
        if made not in ("0", "1") or value not in ("2", "3"):
            problems.append(f"shot {item} has a bad made or value")
        if seq in seen:
            problems.append(f"shot {item} repeats seq {seq}")
        seen.add(seq)
    if len(s["Shots"]) > 100:
        problems.append(f"{len(s['Shots'])} shots, more than the chart's 100")
    return problems


def describe(e, s):
    result = "makes" if e["made"] else "misses"
    if e["kind"] == "fg":
        what = f"{result} {e['value']}"
    else:
        what = f"{result} FT"
    return f"Q{e['period']} {e['clock']:>5}  {what:<9}  {e['pts']:>2} pts   FG {s['FG']:<6} 3PT {s['ThreePT']:<5} FT {s['FT']}"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="game seconds per real second (default 20)")
    ap.add_argument("--from", dest="start", type=int, default=1, choices=(1, 2, 3, 4), help="quarter to start playing from")
    ap.add_argument("--dry-run", action="store_true", help="build and print every update without contacting Unreal; exit 1 on any problem")
    ap.add_argument("--payload-fga", type=int, help="print the parameters after this many field-goal attempts, then exit")
    ap.add_argument("--payload-period", type=int, choices=(1, 2, 3, 4), help="print the parameters at the end of this quarter, then exit")
    args = ap.parse_args()

    timeline, events = load_timeline()

    if args.payload_fga is not None:
        played, n = [], 0
        for e in events:
            if e["kind"] == "fg":
                if n == args.payload_fga:
                    break
                n += 1
            played.append(e)
        print(json.dumps(state(timeline, played)))
        return
    if args.payload_period is not None:
        print(json.dumps(state(timeline, [e for e in events if e["period"] <= args.payload_period])))
        return

    if args.dry_run:
        played, problems = [], []
        for e in events:
            played.append(e)
            s = state(timeline, played)
            print(describe(e, s))
            problems += [f"after seq {e['seq']}: {p}" for p in check_shots(s)]
            if points(s) != e["pts"]:
                problems.append(f"after seq {e['seq']}: counters give {points(s)} pts, the timeline says {e['pts']}")
        ok, line = final_line(state(timeline, played))
        print(line)
        print(f"Dry run: {len(events)} events ({sum(e['kind'] == 'fg' for e in events)} FG, "
              f"{sum(e['kind'] == 'ft' for e in events)} FT), {len(problems)} problem(s).")
        for p in problems:
            print("  " + p)
        sys.exit(0 if ok and not problems else 1)

    obj = find_actor()
    before = [e for e in events if e["period"] < args.start]
    to_play = [e for e in events if e["period"] >= args.start]
    start_t = (args.start - 1) * timeline["periodSeconds"]

    print(f"{timeline['title']}: {timeline['player']['name']}, {timeline['date']}, {timeline['venue']}")
    print(f"Replaying from Q{args.start} at {args.speed}x into {obj} (REPLAY tag on).")
    call(obj, "SetDataDelayed", {"bDelayed": False})
    call(obj, "UpdateShotChart", state(timeline, before))
    call(obj, "TakeIn", {})

    played = list(before)
    clock = start_t
    t0 = time.monotonic()
    try:
        for e in to_play:
            # Wait for this event's game time, scaled; tied to the start so delays don't add up.
            due = t0 + (e["t"] - start_t) / args.speed
            time.sleep(max(0.0, due - time.monotonic()))
            played.append(e)
            s = state(timeline, played)
            call(obj, "UpdateShotChart", s)
            print(describe(e, s), flush=True)
            clock = e["t"]
    except KeyboardInterrupt:
        print(f"\nStopped at game time {clock // 60}:{clock % 60:02d}; the chart keeps what it shows.")
        return

    ok, line = final_line(state(timeline, played))
    print(line)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
