#!/usr/bin/env bash
# One checkpoint of the program output: renders a frame through ProgramCamera (UCCFrameCheck::CheckProgramText
# over Remote Control, 127.0.0.1 only), saves it to Saved/CCChecks/<name>.png, and fails if:
#   - the graphics on air aren't exactly the expected ones,
#   - any string is drawn as a block or not at all,
#   - any part of an off-air graphic renders, or there are lit pixels outside every on-air graphic,
#   - two graphics draw in the same place.
# If a CC Camera Rig is mid-move, it waits (up to 15 s) for the camera to be back on the program frame first
# (CC_ANY_FRAME=1: checks the frame as it is, e.g. at the peak of a push-in).
#   - an on-air graphic is drawn outside title safe (96 / 54 px),
#
#   scripts/check_frame.sh <name> <expected on air...>     e.g. check_frame.sh kobe CCShotChart CCTicker
#   scripts/check_frame.sh clear none                      an empty frame
#   scripts/check_frame.sh peak any                        whatever is on air
#
# Expected: actor names (CCScoreBug_1) or classes (CCScoreBug). Prints the findings; exits 1 on any failure.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

[ $# -ge 2 ] || { echo "usage: $0 <name> <expected on air...|none>" >&2; exit 2; }
name="$1"; shift
names=("${@##*.}")   # object paths work too: /Game/Main.Main:PersistentLevel.CCScoreBug_1 -> CCScoreBug_1
expect="$(IFS=,; echo "${names[*]}")"
[ "$expect" != any ] || expect=""   # any: whatever is on air (the other checks still apply)
# Frame checks judge the program frame only: if a camera move is under way (CC Camera Rig), wait for it to end.
# CC_ANY_FRAME=1 checks the frame as it is, mid-move (the peak of a push-in).
if [ "${CC_ANY_FRAME:-}" != 1 ] && rig="$(OBJECT_PATH= find_actor CCCameraRig 2>/dev/null)"; then
  for _ in $(seq 1 60); do [ "$(read_prop "$rig" bOnProgramFrame)" = True ] && break; sleep 0.25; done
  if [ "$(read_prop "$rig" bOnProgramFrame)" != True ]; then
    echo "  CHECK $name: FAIL the camera is still moving after 15 s (CCCameraRig CurrentPreset $(read_prop "$rig" CurrentPreset))"
    exit 1
  fi
fi
out="$(rc_call "/Script/CommonCourtBroadcast.Default__CCFrameCheck" CheckProgramText \
  "$(json 'dict(ExpectOnAir=a[0], FrameName=a[1])' "$expect" "$name")" 2>&1)" || true
if ! grep -q '^HTTP 200$' <<<"$out"; then
  echo "  CHECK $name: CheckProgramText call failed (allowlist row in docs/GRAPHICS.md):"; sed 's/^/    /' <<<"$out"
  exit 1
fi
# The ticker's crawl window: letters half under the label block or the end cap are measured, not judged.
clip=""
if tick="$(find_actor CCTicker 2>/dev/null)" && [ "$(read_prop "$tick" bOnAir)" = True ]; then
  x0="$(read_prop "$tick" CanvasRect | cut -d, -f1)"; w="$(read_prop "$tick" CanvasRect | cut -d, -f3)"
  lb="$(read_prop "$tick" LabelBlockWidth | cut -d. -f1)"
  clip="${tick##*.}:$((x0 + lb + 1)):$((x0 + w - 40))"
fi
set +e
report="$(sed '$d' <<<"$out" | CC_CLIP="$clip" python3 -I "$HERE/frame_report.py")"
code=$?
set -e
grep -qx END <<<"$report" || { echo "  CHECK $name: the frame report did not finish"; exit 1; }
sed -e '/^END$/d' -e "s/^/  CHECK $name: /" <<<"$report"
exit "$code"
