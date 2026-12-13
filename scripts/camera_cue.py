#!/usr/bin/env python3
"""Camera cues for the replays' --camera option: a slow push-in on a key moment (CC Camera Rig, docs/CAMERA.md).

    import camera_cue
    camera_cue.push("CCLowerThird_1")        # PushIn toward that on-air graphic: 4 s in, 2 s hold, 2 s back

The camera is dressing, not data: a push the rig refuses (focus off air, no ProgramCamera) is printed and the
replay carries on; a missing rig is printed once. Moves never stack: a push started mid-move restarts from the
program frame. Talks to 127.0.0.1:30010 only, calling the allowlisted CCCameraRig CameraMove.
"""
import json
import os
import urllib.error
import urllib.request

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
_rig = None
_missing = False


def _put(route, body):
    req = urllib.request.Request(RC + route, data=json.dumps(body).encode(), method="PUT",
                                 headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=5) as r:
            return r.status, r.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()
    except urllib.error.URLError:
        return 0, ""


def _find():
    global _rig, _missing
    if _rig or _missing:
        return _rig
    for name in ["CCCameraRig"] + [f"CCCameraRig_{i}" for i in range(10)]:
        path = f"{LEVEL_PREFIX}.{name}"
        if _put("/remote/object/describe", {"ObjectPath": path})[0] == 200:
            _rig = path
            return _rig
    _missing = True
    print("         camera: no CC Camera Rig placed; no push-ins", flush=True)
    return None


def move(preset, focus=""):
    """Starts a camera move; returns True if the rig took it."""
    rig = _find()
    if not rig:
        return False
    code, body = _put("/remote/object/call", {"ObjectPath": rig, "FunctionName": "CameraMove",
                                              "Parameters": {"Preset": preset, "Focus": focus}, "GenerateTransaction": False})
    if code != 200:
        print(f"         camera: CameraMove failed: HTTP {code} {body.strip()[:120]}", flush=True)
        return False
    code, body = _put("/remote/object/property", {"ObjectPath": rig, "PropertyName": "CurrentPreset", "Access": "READ_ACCESS"})
    took = code == 200 and json.loads(body).get("CurrentPreset") == preset
    print(f"         camera: {preset}" + (f" on {focus.rsplit('.', 1)[-1]}" if focus else "")
          + ("" if took else " refused (see LogCCCamera)"), flush=True)
    return took


def push(focus=""):
    return move("PushIn", focus.rsplit(".", 1)[-1] if focus else "")
