"""The CLEAR's Remote Control calls from one process (scripts/clear_all.sh): the same allowlisted calls in the same
order as one curl + python per call made, about 4x faster.

    python3 -I scripts/clear_calls.py off      # every graphic: SetDataDelayed false, TakeOut, palette accent, no credit;
                                               # the rig: Program, ClearBackground
    python3 -I scripts/clear_calls.py views    # the charts back to their first view

Prints "found N" (graphics placed) and "camera: ..."; each refused call on its own line; exit 1 if any.
Talks to 127.0.0.1:30010 only.
"""
import json
import os
import sys
import urllib.error
import urllib.request

RC = "http://127.0.0.1:30010"
PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
GRAPHICS = ["CCScoreBug", "CCTicker", "CCLowerThird", "CCStatCard", "CCShotChart", "CCFootballBug", "CCQBDuel",
            "CCPassChart", "CCBaseballBug", "CCPitchSequence", "CCSprayChart", "CCLeaderTower", "CCPhotoFinish",
            "CCSlate", "CCLeftPanel"]
VIEWS = [("CCShotChart", "Shots"), ("CCPassChart", "Grid"), ("CCSprayChart", "Balls"), ("CCLeaderTower", "Rows")]


def put(path, body):
    req = urllib.request.Request(RC + path, data=json.dumps(body).encode(), method="PUT",
                                 headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status, r.read().decode(errors="replace")
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode(errors="replace")


def find(prefix):
    for name in [prefix] + [f"{prefix}_{i}" for i in range(10)]:
        obj = f"{PREFIX}.{name}"
        if put("/remote/object/describe", {"ObjectPath": obj})[0] == 200:
            return obj
    return None


failed = 0


def call(obj, fn, params):
    global failed
    code, body = put("/remote/object/call", {"ObjectPath": obj, "FunctionName": fn, "Parameters": params,
                                             "GenerateTransaction": False})
    if code != 200:
        failed = 1
        print(f"  {fn} on {obj.rsplit('.', 1)[-1]} failed: HTTP {code} {body.strip()[:300]}")


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    if what == "off":
        found = 0
        for g in GRAPHICS:
            obj = find(g)
            if not obj:
                print(f"  (no {g} placed; skipped)")
                continue
            found += 1
            call(obj, "SetDataDelayed", {"bDelayed": False})
            call(obj, "TakeOut", {})
            call(obj, "SetTeamAccent", {"Bar": "", "Ink": ""})   # back to the palette accent
            if g != "CCSlate":
                call(obj, "SetCredit", {"Credit": ""})           # no data credit in the strip
            if g == "CCScoreBug":
                call(obj, "SetTeamColors", {"AwayColor": "", "HomeColor": ""})
        print(f"found {found}")
        rig = find("CCCameraRig")
        if rig:
            call(rig, "Program", {})
            call(rig, "ClearBackground", {})                     # the photo fades to black
            print("camera: camera on Program, background black")
        else:
            print("camera: no CC Camera Rig placed")
    elif what == "views":
        for g, view in VIEWS:
            obj = find(g)
            if obj:
                call(obj, "Transform", {"View": view})
    else:
        sys.exit(__doc__)
    sys.exit(failed)


if __name__ == "__main__":
    main()
