#!/usr/bin/env bash
# Motion check on what the operator sees: reads the editor's level viewport (piloting ProgramCamera) on consecutive
# frames while graphics move (UCCFrameCheck::StartMotionCapture over Remote Control, 127.0.0.1 only) and compares
# the text edges with the same text at rest. Smeared text (temporal anti-aliasing history, motion blur) has wider
# edges; doubled text has more of them. Ends PASS or FAILED.
#
#   scripts/test_motion.sh
#
# Unreal must be open and IN FRONT (a background editor draws few frames), level Main loaded. Frames are saved as
# Saved/CCChecks/motion-*-motion-NN.png to look at.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
ROOT="$(cd "$HERE/.." && pwd)"
CHK="$ROOT/Saved/CCChecks"
FC=/Script/CommonCourtBroadcast.Default__CCFrameCheck

rc_up || exit 1
TICK="$(find_actor CCTicker)" || exit 1
BUG="$(find_actor CCScoreBug)" || exit 1
CARD="$(find_actor CCPhotoFinish)" || exit 1
LOWER="$(find_actor CCLowerThird)" || exit 1

# capture <name> <frames> <x,y,w,h>: frames from the viewport into $CHK/<name>-motion.txt
capture() {
  local out; out="$(rc_call "$FC" StartMotionCapture "$(json 'dict(FrameName=a[0], Frames=int(a[1]), Region=a[2])' "$1" "$2" "$3")" 2>&1)"
  if ! grep -q '"started|' <<<"$out"; then bad "$1: StartMotionCapture: $(tr -d '\n' <<<"$out")"; return 1; fi
  for _ in $(seq 1 80); do grep -qx done "$CHK/$1-motion.txt" 2>/dev/null && return 0; sleep 0.1; done
  bad "$1: the capture did not finish"; return 1
}
compare() { python3 -I "$HERE/motion_report.py" compare "$CHK/$1-motion.txt" "$CHK/$2-motion.txt" "$3" "$4" "$5" || fails=$((fails + 1)); }
# A property write without an undo transaction, so the level isn't marked as changed (no save prompt on quit).
setprop() {
  curl -sS -o /dev/null -X PUT "$RC/remote/object/property" -H "Content-Type: application/json" \
    --data "$(json 'dict(ObjectPath=a[0], PropertyName=a[1], PropertyValue={a[1]: float(a[2])}, Access="WRITE_ACCESS", GenerateTransaction=False)' "$1" "$2" "$3")"
}
rect() { read_prop "$1" CanvasRect; }
clear_all() {
  for g in CCScoreBug CCTicker CCLowerThird CCStatCard CCShotChart CCQBDuel CCPassChart CCPitchSequence CCSprayChart CCLeaderTower CCPhotoFinish CCFootballBug CCBaseballBug; do
    obj="$(find_actor "$g" 2>/dev/null)" && rc_call "$obj" TakeOut '{}' >/dev/null 2>&1 || true
  done
}
SPEED="$(read_prop "$TICK" CrawlSpeed)"
trap 'setprop "$TICK" CrawlSpeed "$SPEED" || true' EXIT
osascript -e 'tell application "UnrealEditor" to activate' >/dev/null 2>&1 || true

step "1/4 ON THIS DAY crawl (June 19, 2016): at rest, then moving at $SPEED px/s"
clear_all
sleep 1
check_call "$TICK" UpdateCrawl "$(python3 -I "$HERE/on_this_day.py" 06-19)"
check_call "$TICK" TakeIn '{}'
sleep 1.5
IFS=, read -r x y w h <<<"$(rect "$TICK")"
lb="$(read_prop "$TICK" LabelBlockWidth)"; lb="${lb%.*}"
REG="$((x + lb + 10)),$((y + 6)),$((w - lb - 60)),$((h - 12))"
setprop "$TICK" CrawlSpeed 0
sleep 0.5
capture motion-crawl-rest 4 "$REG"
setprop "$TICK" CrawlSpeed "$SPEED"
sleep 1
capture motion-crawl 12 "$REG"
compare motion-crawl-rest motion-crawl 0.6 1.15 "crawl text"

step "2/4 Rolling digits on the score bug: 89 -> 92 (Game 7, Irving's three)"
check_call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/g7.py" bug --moment 5)"
check_call "$BUG" TakeIn '{}'
sleep 2
REG="$(rect "$BUG")"
capture motion-roll-rest 4 "$REG"
check_call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/g7.py" bug --moment 6)"
capture motion-roll 10 "$REG"
compare motion-roll-rest motion-roll 0.6 - "rolling digits"

step "3/4 Card swing-in with row reveals (photo finish), and its light sweep"
check_call "$CARD" UpdatePhotoFinish "$(python3 -I "$HERE/daytona16.py" finish)"
check_call "$CARD" TakeIn '{}'
sleep 2
REG="$(rect "$CARD")"
capture motion-card-rest 4 "$REG"
check_call "$CARD" TakeOut '{}'
sleep 1.2
check_call "$CARD" TakeIn '{}'
sleep 0.35
capture motion-card 14 "$REG"
compare motion-card-rest motion-card 0.8 1.2 "card swing and sweep"

step "4/4 Lower third TAKE with its light sweep (Game 7, The Shot)"
check_call "$LOWER" UpdateLowerThird "$(python3 -I -c 'import sys,json; sys.path.insert(0,sys.argv[1]); import g7; print(json.dumps(g7.moments(g7.load())[6][3]))' "$HERE")"
check_call "$LOWER" TakeIn '{}'
sleep 2
REG="$(rect "$LOWER")"
capture motion-lower-rest 4 "$REG"
check_call "$LOWER" TakeOut '{}'
sleep 1.2
check_call "$LOWER" TakeIn '{}'
sleep 0.4
capture motion-lower 12 "$REG"
compare motion-lower-rest motion-lower 0.8 1.2 "lower third and sweep"

finish
