# CC Camera Rig (C++)

A small camera controller (`ACCCameraRig`, `Source/CommonCourtBroadcast/CCCameraRig.h/.cpp`) that moves the level's
**ProgramCamera** (the camera actor labelled ProgramCamera, [FRAME.md](FRAME.md) C) in slow, broadcast-paced moves,
and always ends back on the program frame. Driven over Remote Control on `127.0.0.1:30010`. Not a graphic: it draws
nothing and takes no slot.

| Preset | What it does | Default timing |
|---|---|---|
| `PushIn` | A slow push toward `Focus` (an **on-air** graphic's name or label, e.g. `CCScoreBug_1`; empty = frame centre). The camera travels along the line to a point on the focus graphic without turning, so that point stays where it is on screen and the graphic grows around it (by up to about 7.5%). **Every other graphic rides with the camera** and stays exactly where it is on screen. The point and the amount keep the grown graphic **inside title safe** and 8 px clear of every other on-air graphic: the score bug on the title-safe corner grows from that corner (96,54); a lower third on the left margin grows right and evenly up and down; a graphic with no room is pushed less, or not at all. Read back as `PushScale` (e.g. 1.070) and `PushAnchor` (`"x,y"`). Then a hold, then back. | 4 s in, 2 s hold, 2 s back |
| `OrbitCourt` | A slow orbit around the shot chart's court (it must be on air): out 8° about the court's vertical axis and back, the camera turning with it, so the court stays put and its 3D shows; every other graphic turns with the camera and stays put on screen. | 8 s out and back |
| `Program` | Straight back to the program frame, at once (also ends a move early). | at once |

- **The program frame** is wherever ProgramCamera stands when a move starts from rest (read back as
  `ProgramLocation` / `ProgramRotation`). Every move ends there exactly, and a new move started mid-move starts
  from there, so moves never stack.
- **Frame checks** judge only the program frame: `scripts/check_frame.sh` waits (up to 15 s) for
  `bOnProgramFrame` before it renders.
- Moving the camera doesn't save anything: the level keeps the camera's saved place.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `CameraMove` | `Preset` (`PushIn`, `OrbitCourt`, `Program`), `Focus` (PushIn only; may be empty) | **Refused** (logged, nothing changes) if: no ProgramCamera in the level; an unknown preset; a focus that names no graphic, or one that isn't on air; OrbitCourt with the shot chart off air. Names in refusals are cut to 60 characters. |
| `Program` | none | Same as `CameraMove("Program", "")`. |
| `SetBackground` | `File` (a file name in `data/backgrounds/`), `Credit` ("Photo: <author>, Wikimedia Commons, <licence>", at most 72 characters) | The background photo behind the graphics ([GRAPHICS.md](GRAPHICS.md#background-photos)). **Refused** (logged, nothing changes) for a path or a name that isn't .jpg/.png, a credit not in that form or too long, a file that can't be read. Read-backs `ShownBackground`, `ShownPhotoCredit`. |
| `ClearBackground` | none | Plain black again (the photo fades out). |

Read-only properties for checks: `CurrentPreset` (`PushIn`, `OrbitCourt` or `Program` at rest), `CurrentFocus`,
`bOnProgramFrame`, `ProgramLocation`, `ProgramRotation`. Settings in **Details → CameraRig**: `PushAmount` (0.07),
`PushSeconds`, `PushHoldSeconds`, `ReturnSeconds`, `OrbitDegrees`, `OrbitSeconds`. Buttons **Try Push In**,
**Try Orbit Court** and **Program** try the moves by hand.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Camera Rig**, drag it into the viewport.
2. **Details → Transform**: **Location** `X 0, Y -3000, Z 0`, **Rotation** `X 0, Y 0, Z 0`. It draws nothing, so
   its place doesn't matter; this keeps it out of the way behind the camera.
3. **File → Save Current Level**.

**2. Allowlist** (already in `Config/DefaultRemoteControl.ini`; your per-user settings override it, so add them in
**Edit → Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls**, as in
[GRAPHICS.md](GRAPHICS.md)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCCameraRig` | `CameraMove` |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `Program` |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `SetBackground` |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `ClearBackground` |

## Test

```bash
scripts/test_camera.sh
```

Seven steps, with Unreal **in front** (a background editor runs slow and the moves take longer). It reads values
back, checks the editor log, judges the frame after each move and at the **peak** of each move (`CC_ANY_FRAME=1 scripts/check_frame.sh <name> any`:
every on-air graphic drawn inside title safe, no overlaps, no stray ink), and prints `PASS` or `FAILED: n check(s)`.
Peak frames: `Saved/CCChecks/camera-push.png`, `camera-push-lower.png`, `camera-orbit.png`.

In the replays (`--camera`), `scripts/camera_cue.py` checks every push's peak frame the same way, in the background
(PushSeconds + 0.5 s after the cue), prints `camera: peak frame … OK` or `FAILED`, and writes failures to
`Saved/CCChecks/peak-failed.txt`; `scripts/demo_lib.sh` stops on one. `CC_PEAK_CHECK=0` skips it.

### What you should see

| Step | Viewport | Output Log (`LogCCCamera`) |
|---|---|---|
| 1 | Only the score bug: CLE 93, GSW 89, FINAL; the camera still | `CameraMove Program` |
| 2 | The view slowly pushes in toward the score bug, which grows where it is; holds; eases back | `CameraMove PushIn on CCScoreBug_1` |
| 3 | A push starts and cuts straight back after 1 s | `CameraMove PushIn…`, `CameraMove Program` |
| 4 | Amber DATA DELAYED on the bug; a push starts, then cuts back | `CameraMove PushIn…`, `CameraMove Program` |
| 5 | The bug goes; Kobe's shot chart comes in; the view swings slowly around the court and back, the court staying put | `CameraMove OrbitCourt` |
| 6 | The chart goes; nothing moves | refusals: `unknown preset 'Zoom'`, `no graphic named 'NoSuchGraphic'…`, the long name cut to 60, `CCPhotoFinish_1 is not on air`, `OrbitCourt needs the shot chart on air` |
| 7 | The bug comes in; a push toward the frame centre, cut back | `CameraMove PushIn`, `CameraMove Program` |
