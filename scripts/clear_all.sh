#!/usr/bin/env bash
# CLEAR: takes every graphic off air, turns DATA DELAYED off on all of them, puts the charts back to their first
# view, sends the camera back to Program
# (CC Camera Rig), then checks a frame through ProgramCamera: nothing may be on air and nothing may render.
# Use it at the start, between segments and at the end of every video, or any time as the panic button.
#
#   scripts/clear_all.sh              # frame saved to Saved/CCChecks/clear.png
#   scripts/clear_all.sh demo-start   # ...or under another name
#
# Exits 1 if any call is refused or the frame isn't empty. Talks to 127.0.0.1:30010 only, calling the
# allowlisted TakeOut, SetDataDelayed, SetTeamAccent, SetTeamColors, SetCredit, the charts' Transform (back to their first
# view) and CCCameraRig Program and ClearBackground (docs/GRAPHICS.md, docs/CAMERA.md).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
name="${1:-clear}"
rc_up || exit 1

# One process makes the calls (scripts/clear_calls.py): about 2 s instead of 8.
out="$(python3 -I "$HERE/clear_calls.py" off)" && failed=0 || failed=1
grep -v '^found \|^camera: ' <<<"$out" || true
found="$(sed -n 's/^found //p' <<<"$out")"; camera="$(sed -n 's/^camera: //p' <<<"$out")"
[ "$failed" -eq 0 ] || { echo "CLEAR: a call was refused (above)."; exit 1; }
sleep 1.2   # TakeOut animations (0.4-1 s) finish; check_frame.sh also waits for the camera to settle
# The charts back to their first view (off air: no animation), so the next take-in starts from it.
python3 -I "$HERE/clear_calls.py" views || failed=1
[ "$failed" -eq 0 ] || { echo "CLEAR: a Transform reset was refused (above)."; exit 1; }
if "$HERE/check_frame.sh" "$name" none; then
  echo "CLEAR: $found graphics off air, DATA DELAYED off, $camera; frame empty (Saved/CCChecks/$name.png)."
else
  echo "CLEAR: the frame isn't empty (Saved/CCChecks/$name.png)."; exit 1
fi
