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

GRAPHICS=(CCScoreBug CCTicker CCLowerThird CCStatCard CCShotChart CCFootballBug CCQBDuel CCPassChart
          CCBaseballBug CCPitchSequence CCSprayChart CCLeaderTower CCPhotoFinish CCSlate CCLeftPanel)
failed=0
call() {
  local out; out="$(rc_call "$1" "$2" "$3" 2>&1)" || true
  grep -q '^HTTP 200$' <<<"$out" || { echo "  $2 on ${1##*.} failed:"; sed 's/^/    /' <<<"$out"; failed=1; }
}
found=0
for g in "${GRAPHICS[@]}"; do
  obj="$(OBJECT_PATH= find_actor "$g" 2>/dev/null)" || { echo "  (no $g placed; skipped)"; continue; }
  found=$((found + 1))
  call "$obj" SetDataDelayed '{"bDelayed": false}'
  call "$obj" TakeOut '{}'
  call "$obj" SetTeamAccent '{"Bar": "", "Ink": ""}'   # back to the palette accent (team colours: scripts/team_colors.py)
  [ "$g" = CCSlate ] || call "$obj" SetCredit '{"Credit": ""}'   # no data credit in the strip (scripts/credits.py)
  [ "$g" != CCScoreBug ] || call "$obj" SetTeamColors '{"AwayColor": "", "HomeColor": ""}'
done
if rig="$(OBJECT_PATH= find_actor CCCameraRig 2>/dev/null)"; then
  call "$rig" Program '{}'
  call "$rig" ClearBackground '{}'   # the photo fades to black (scripts/backgrounds.py)
  camera="camera on Program, background black"
else
  camera="no CC Camera Rig placed"
fi
[ "$failed" -eq 0 ] || { echo "CLEAR: a call was refused (above)."; exit 1; }
sleep 1.2   # TakeOut animations (0.4-1 s) finish; check_frame.sh also waits for the camera to settle
# The charts back to their first view (off air: no animation), so the next take-in starts from it.
for pair in CCShotChart:Shots CCPassChart:Grid CCSprayChart:Balls CCLeaderTower:Rows; do
  obj="$(OBJECT_PATH= find_actor "${pair%%:*}" 2>/dev/null)" || continue
  call "$obj" Transform "{\"View\": \"${pair#*:}\"}"
done
[ "$failed" -eq 0 ] || { echo "CLEAR: a Transform reset was refused (above)."; exit 1; }
if "$HERE/check_frame.sh" "$name" none; then
  echo "CLEAR: $found graphics off air, DATA DELAYED off, $camera; frame empty (Saved/CCChecks/$name.png)."
else
  echo "CLEAR: the frame isn't empty (Saved/CCChecks/$name.png)."; exit 1
fi
