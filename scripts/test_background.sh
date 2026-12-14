#!/usr/bin/env bash
# Background clips (data/backgrounds.json, Wikimedia Commons; scripts/backgrounds.py): every clip's licence,
# files and checksums; each Classic's clip on air alone and playing (looping), its credit in the credit strip, dark
# enough as measured on air;
# full pages of graphics over a clip, frame-checked (every string legible over it, no stray ink, no overlaps); the
# slate over a clip (the strip goes off under it, the slate carries the credit as a line); the drift; the refusals; then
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
bg() {   # bg <classic>: that Classic's clip up, checked through the rig's read-backs
  up CCCameraRig SetBackground "$(py backgrounds.py args "$1")"
  expect "$RIG" ShownBackground "$(py backgrounds.py args "$1" | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["File"])')"
  expect "$RIG" ShownPhotoCredit "$(py backgrounds.py credit "$1")"
}
frame() {   # frame <name> <expected on air...>: the frame check, and the backdrop line it printed
  local out
  if out="$(bash "$HERE/check_frame.sh" "background-$1" "${@:2}" 2>&1)"; then ok "$1: frame check passed"; else echo "$out"; bad "$1: frame check"; fi
  grep -q "INFO background " <<<"$out" && ok "$1: $(grep -o 'background .*' <<<"$out" | head -1)" || bad "$1: no background in the frame report"
}
trap clear_all EXIT
clear_all

step "1/7 The data: Commons file page, author, licence (PD, CC0, CC BY, CC BY-SA only), revision, checksum"
if out="$(py backgrounds.py check)"; then ok "backgrounds.py check: $(echo "$out" | tail -1)"; else echo "$out"; bad "backgrounds.py check"; fi

step "2/7 Each Classic's clip alone: playing, blurred, darkened, its credit in the credit strip above the ticker, nothing else lit"
for c in g7 kobe rams sb51 ws daytona; do
  bg "$c"
  sleep 1.6   # the fade up from black
  BACK="$(find_actor CCBackdrop)"
  expect "$BACK" bClipPlaying True
  t1="$(read_prop "$BACK" ClipSeconds)"; sleep 1; t2="$(read_prop "$BACK" ClipSeconds)"
  python3 -I -c 'import sys; sys.exit(0 if float(sys.argv[2]) != float(sys.argv[1]) else 1)' "$t1" "$t2" && ok "$c: the clip moves ($t1 -> $t2 s)" || bad "$c: the clip is frozen at $t1 s"
  expect "$(find_actor CCCreditStrip)" ShownCredits "$(py backgrounds.py credit "$c" | python3 -I -c 'import sys; print(sys.stdin.read().strip().upper())')"
  frame "alone-$c" none
done

step "3/7 Graphics over a clip: Kobe's 81 (bug, shot chart, panel) over downtown Los Angeles (no sports crawl that day)"
bg kobe
up CCScoreBug UpdateScoreBug "$(py left_panel.py kobe --bug --final)"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py kobe --period 4)"
for c in CCScoreBug CCShotChart CCLeftPanel; do up "$c" TakeIn '{}'; done
sleep 1.6
frame kobe-page CCScoreBug CCShotChart CCLeftPanel
clear_all

step "4/7 Graphics over a clip: World Series Game 1 (bug, spray chart, panel, ticker) over Dodger Stadium"
bg ws
up CCBaseballBug UpdateBaseballBug "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.bug_after(t, len(t["plays"]) - 1)))' "$HERE")"
up CCSprayChart UpdateSprayChart "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.spray_state(t, upto=len(t["plays"]) - 1)))' "$HERE")"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ws)"
up CCTicker UpdateCrawl "$(py on_this_day.py 10-25)"
for c in CCBaseballBug CCSprayChart CCLeftPanel CCTicker; do up "$c" TakeIn '{}'; done
sleep 1.6
frame ws-page CCBaseballBug CCSprayChart CCLeftPanel CCTicker
clear_all

step "5/7 The slate over a clip: the clip's credit is a line on the slate; the credit strip goes off under it"
bg g7
sleep 1.6
up CCSlate UpdateSlate "$(py slates.py open g7 --photos)"
up CCSlate TakeIn '{}'
sleep 1.6
expect "$(find_actor CCCreditStrip)" bOnAir False
frame slate CCSlate
up CCSlate TakeOut '{}'
sleep 1.2
expect "$(find_actor CCCreditStrip)" bOnAir True

step "6/7 The drift (slow, within 2% of the frame) and the refusals (a path, a still image, a bad credit, a missing file)"
d1="$(read_prop "$(find_actor CCBackdrop)" DriftPx)"; sleep 2; d2="$(read_prop "$(find_actor CCBackdrop)" DriftPx)"
if [ "$d1" != "$d2" ] && python3 -I -c 'import sys; v=[abs(float(x)) for p in sys.argv[1:] for x in p.split(",")]; sys.exit(0 if max(v) <= 38.4 else 1)' "$d1" "$d2"; then
  ok "drifting: $d1 -> $d2 px in 2 s"
else
  bad "drift $d1 -> $d2 (should move, and stay within 38 px)"
fi
log_mark
up CCCameraRig SetBackground '{"File": "../../Config/x.mp4", "Credit": "Video: A, Wikimedia Commons, CC BY 4.0"}'
up CCCameraRig SetBackground '{"File": "oracle.jpg", "Credit": "Photo: Quintin Soloviev, Wikimedia Commons, CC BY 4.0"}'
up CCCameraRig SetBackground '{"File": "oracle.mp4", "Credit": "Quintin Soloviev"}'
up CCCameraRig SetBackground '{"File": "nothere.mp4", "Credit": "Video: A, Wikimedia Commons, CC BY 4.0"}'
sleep 1.5   # the editor writes its log a moment later
expect_log LogCCCamera "isn't a plain file name in data/backgrounds" "a path"
expect_log LogCCCamera "isn't an .mp4 file name" "a still image"
expect_log LogCCCamera "the credit must read" "a credit without the Commons form"
expect_log LogCCCamera "couldn't read" "a missing file"
expect "$RIG" ShownBackground "$(py backgrounds.py args g7 | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["File"])')"

step "7/7 ClearBackground: plain black again (for overlays and keying), and CLEAR does the same"
up CCCameraRig ClearBackground '{}'
expect "$RIG" ShownBackground ""
sleep 1.8   # the fade to black
expect "$(find_actor CCBackdrop)" bPhotoOn False
if out="$(bash "$HERE/check_frame.sh" background-black none 2>&1)" && ! grep -q "INFO background " <<<"$out"; then ok "black: frame empty, no clip"; else echo "$out"; bad "black frame"; fi
bg daytona
clear_all
expect "$RIG" ShownBackground ""

finish
