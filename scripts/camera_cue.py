#!/usr/bin/env python3
"""Camera cues for the replays' --camera option: a slow push-in on a key moment (CC Camera Rig, docs/CAMERA.md).

    import camera_cue
    camera_cue.push("CCLowerThird_1")        # PushIn toward that on-air graphic: 4 s in, 2 s hold, 2 s back

Every accepted push has its peak frame checked (scripts/check_frame.sh with CC_ANY_FRAME=1, in the background,
PushSeconds + 0.5 s after the cue): every on-air graphic inside title safe, no overlaps, no stray ink. A failure is
printed and written to Saved/CCChecks/peak-failed.txt (scripts/demo_lib.sh stops on it). CC_PEAK_CHECK=0 skips it.

The camera is dressing, not data: a push the rig refuses (focus off air, no ProgramCamera) is printed and the
replay carries on; a missing rig is printed once. Moves never stack: a push started mid-move restarts from the
program frame. Talks to 127.0.0.1:30010 only, calling the allowlisted CCCameraRig CameraMove.
"""
import json
import os
import subprocess
import threading
import time
import urllib.error
import urllib.request

RC = "http://127.0.0.1:30010"
LEVEL_PREFIX = os.environ.get("LEVEL_PREFIX", "/Game/Main.Main:PersistentLevel")
_rig = None
_missing = False
_peaks = 0
_checking = 0          # peak checks still running
_lock = threading.Lock()
HERE = os.path.dirname(os.path.abspath(__file__))
FAILED = os.path.join(HERE, "..", "Saved", "CCChecks", "peak-failed.txt")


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


def _read(prop):
    code, body = _put("/remote/object/property", {"ObjectPath": _rig, "PropertyName": prop, "Access": "READ_ACCESS"})
    return json.loads(body).get(prop) if code == 200 else None


def peak_pending():
    """True while a push-in's peak check is still running: the replays keep its lower third on air until it ends,
    so the peak frame never catches the focus on its way out."""
    return _checking > 0


def _peak_check(name, wait):
    global _checking
    try:
        _check_peak(name, wait)
    finally:
        with _lock:
            _checking -= 1


def _check_peak(name, wait):
    time.sleep(wait)
    r = subprocess.run(["bash", os.path.join(HERE, "check_frame.sh"), name, "any"], capture_output=True, text=True,
                       env=dict(os.environ, CC_ANY_FRAME="1"))
    fails = [l.strip() for l in r.stdout.splitlines() if "FAIL" in l]
    if r.returncode == 0:
        print(f"         camera: peak frame {name} OK (inside title safe, no overlaps)", flush=True)
    else:
        print(f"         camera: peak frame {name} FAILED: " + ("; ".join(fails) or r.stdout.strip()[-200:]), flush=True)
        os.makedirs(os.path.dirname(FAILED), exist_ok=True)
        with open(FAILED, "a") as f:
            f.write(f"{name}: " + "; ".join(fails) + "\n")


def push(focus=""):
    global _peaks, _checking
    took = move("PushIn", focus.rsplit(".", 1)[-1] if focus else "")
    if took:
        scale, anchor = _read("PushScale"), _read("PushAnchor")
        if scale:
            print(f"         camera: grows {100 * (scale - 1):.1f}% around {anchor}", flush=True)
        if os.environ.get("CC_PEAK_CHECK", "1") != "0":
            _peaks += 1
            wait = float(_read("PushSeconds") or 4) + 0.5
            name = f"peak-{os.getpid()}-{_peaks}"
            with _lock:
                _checking += 1
            # Not a daemon: the replay waits for its last peak check before it exits.
            threading.Thread(target=_peak_check, args=(name, wait)).start()
    return took
