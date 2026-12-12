#!/usr/bin/env python3
"""Replay Kobe Bryant's 81 (Lakers 122, Raptors 104, Jan 22, 2006) into the CC Shot Chart over Remote Control.

    scripts/replay_shotchart.py                 # 20x (about 2.5 minutes for the game)
    scripts/replay_shotchart.py --speed 5       # 1, 5 or 20
    scripts/replay_shotchart.py --from 3        # start at the 3rd quarter (earlier shots appear at once)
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
SPEEDS = (1, 5, 20)

# Box score (official): what the full replay must add up to. common-court's kobe81.truth.ts holds the same.
FINAL = {"FG": "28-46", "ThreePT": "7-13", "FT": "18-20"}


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


def describe(e, s):
    what = {"fg": f"{'makes' if e['made'] else 'misses'} {e['value']}", "ft": f"{'makes' if e['made'] else 'misses'} FT"}[e["kind"]]
    return f"Q{e['period']} {e['clock']:>5}  {what:<9}  {e['pts']:>2} pts   FG {s['FG']:<6} 3PT {s['ThreePT']:<5} FT {s['FT']}"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="game seconds per real second (default 20)")
    ap.add_argument("--from", dest="start", type=int, default=1, choices=(1, 2, 3, 4), help="quarter to start playing from")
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

    s = state(timeline, played)
    ok = all(s[k] == v for k, v in FINAL.items())
    print(f"Final: FG {s['FG']}, 3PT {s['ThreePT']}, FT {s['FT']}  "
          f"({'matches' if ok else 'DOES NOT MATCH'} the box score {FINAL['FG']}, {FINAL['ThreePT']}, {FINAL['FT']})")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
