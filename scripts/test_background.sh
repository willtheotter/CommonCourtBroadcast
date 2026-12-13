#!/usr/bin/env bash
# Background photos (data/backgrounds.json, Wikimedia Commons; scripts/backgrounds.py): every photo's licence,
# file and checksum; each Classic's photo on air alone, its credit legible bottom right, the photo dark enough;
# full pages of graphics over a photo, frame-checked (every string legible over it, no stray ink, no overlaps); the
# slate over a photo (the credit hides under it, the slate carries it as a line); the drift; the refusals; then
# ClearBackground and CLEAR back to plain black. Ends PASS or FAILED. Talks to 127.0.0.1:30010 only.
#
#   scripts/test_background.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
ALL=(CCScoreBug CCBaseballBug CCShotChart CCSprayChart CCTicker CCLeftPanel CCSlate CCCameraRig)
for c in "${ALL[@]}"; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
RIG="$(o CCCameraRig)"
clear_all() { bash "$HERE/clear_all.sh" background-clear >/dev/null || bad "CLEAR"; }
bg() {   # bg <classic>: that Classic's photo up, checked through the rig's read-backs
  up CCCameraRig SetBackground "$(py backgrounds.py args "$1")"
  expect "$RIG" ShownBackground "$(py backgrounds.py args "$1" | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["File"])')"
  expect "$RIG" ShownPhotoCredit "$(py backgrounds.py credit "$1")"
}
frame() {   # frame <name> <expected on air...>: the frame check, and the backdrop line it printed
  local out
  if out="$(bash "$HERE/check_frame.sh" "background-$1" "${@:2}" 2>&1)"; then ok "$1: frame check passed"; else echo "$out"; bad "$1: frame check"; fi
  grep -q "INFO background photo" <<<"$out" && ok "$1: $(grep -o 'background photo .*' <<<"$out")" || bad "$1: no background photo in the frame report"
}
trap clear_all EXIT
clear_all

step "1/7 The data: Commons file page, author, licence (PD, CC0, CC BY, CC BY-SA only), revision, checksum"
if out="$(py backgrounds.py check)"; then ok "backgrounds.py check: $(echo "$out" | tail -1)"; else echo "$out"; bad "backgrounds.py check"; fi

step "2/7 Each Classic's photo alone: blurred, darkened, its credit legible (15 px) bottom right, nothing else lit"
for c in g7 kobe rams sb51 ws daytona; do
  bg "$c"
  sleep 1.6   # the fade up from black
  BACK="$(find_actor CCBackdrop)"
  expect "$BACK" bCreditShown True
  frame "alone-$c" none
done

step "3/7 Graphics over a photo: Kobe's 81 (bug, shot chart, panel, ticker) over the Staples Center"
bg kobe
up CCScoreBug UpdateScoreBug "$(py left_panel.py kobe --bug --final)"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py kobe --period 4)"
up CCTicker UpdateCrawl "$(py on_this_day.py 01-22)"
for c in CCScoreBug CCShotChart CCLeftPanel CCTicker; do up "$c" TakeIn '{}'; done
sleep 1.6
frame kobe-page CCScoreBug CCShotChart CCLeftPanel CCTicker
clear_all

step "4/7 Graphics over a photo: World Series Game 1 (bug, spray chart, panel, ticker) over Dodger Stadium"
bg ws
up CCBaseballBug UpdateBaseballBug "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.bug_after(t, len(t["plays"]) - 1)))' "$HERE")"
up CCSprayChart UpdateSprayChart "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.spray_state(t, upto=len(t["plays"]) - 1)))' "$HERE")"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ws)"
up CCTicker UpdateCrawl "$(py on_this_day.py 10-25)"
for c in CCBaseballBug CCSprayChart CCLeftPanel CCTicker; do up "$c" TakeIn '{}'; done
sleep 1.6
frame ws-page CCBaseballBug CCSprayChart CCLeftPanel CCTicker
clear_all

step "5/7 The slate over a photo: the photo credit is a line on the slate; the corner credit hides under it"
bg g7
sleep 1.6
up CCSlate UpdateSlate "$(py slates.py open g7 --photos)"
up CCSlate TakeIn '{}'
sleep 1.6
expect "$(find_actor CCBackdrop)" bCreditShown False
frame slate CCSlate
up CCSlate TakeOut '{}'
sleep 1.2
expect "$(find_actor CCBackdrop)" bCreditShown True

step "6/7 The drift (slow, within 2% of the frame) and the refusals (a path, a bad credit, a missing file)"
d1="$(read_prop "$(find_actor CCBackdrop)" DriftPx)"; sleep 2; d2="$(read_prop "$(find_actor CCBackdrop)" DriftPx)"
if [ "$d1" != "$d2" ] && python3 -I -c 'import sys; v=[abs(float(x)) for p in sys.argv[1:] for x in p.split(",")]; sys.exit(0 if max(v) <= 38.4 else 1)' "$d1" "$d2"; then
  ok "drifting: $d1 -> $d2 px in 2 s"
else
  bad "drift $d1 -> $d2 (should move, and stay within 38 px)"
fi
log_mark
up CCCameraRig SetBackground '{"File": "../../Config/x.jpg", "Credit": "Photo: A, Wikimedia Commons, CC BY 4.0"}'
up CCCameraRig SetBackground '{"File": "oracle.jpg", "Credit": "Quintin Soloviev"}'
up CCCameraRig SetBackground '{"File": "nothere.jpg", "Credit": "Photo: A, Wikimedia Commons, CC BY 4.0"}'
sleep 1.5   # the editor writes its log a moment later
expect_log LogCCCamera "isn't a plain file name in data/backgrounds" "a path"
expect_log LogCCCamera "the credit must read" "a credit without the Commons form"
expect_log LogCCCamera "couldn't read" "a missing file"
expect "$RIG" ShownBackground "$(py backgrounds.py args g7 | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["File"])')"

step "7/7 ClearBackground: plain black again (for overlays and keying), and CLEAR does the same"
up CCCameraRig ClearBackground '{}'
expect "$RIG" ShownBackground ""
sleep 1.8   # the fade to black
expect "$(find_actor CCBackdrop)" bPhotoOn False
if out="$(bash "$HERE/check_frame.sh" background-black none 2>&1)" && ! grep -q "background photo" <<<"$out"; then ok "black: frame empty, no photo"; else echo "$out"; bad "black frame"; fi
bg daytona
clear_all
expect "$RIG" ShownBackground ""

finish
