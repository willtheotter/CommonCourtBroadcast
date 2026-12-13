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
SHOT="$(find_actor CCShotChart)" || exit 1
PASS_="$(find_actor CCPassChart)" || exit 1
SPRAY="$(find_actor CCSprayChart)" || exit 1
TOWER="$(find_actor CCLeaderTower)" || exit 1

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
reset_views() {
  rc_call "$SHOT" Transform '{"View": "Shots"}' >/dev/null 2>&1 || true
  rc_call "$PASS_" Transform '{"View": "Grid"}' >/dev/null 2>&1 || true
  rc_call "$SPRAY" Transform '{"View": "Balls"}' >/dev/null 2>&1 || true
  rc_call "$TOWER" Transform '{"View": "Rows"}' >/dev/null 2>&1 || true
}
trap 'setprop "$TICK" CrawlSpeed "$SPEED" || true; clear_all; sleep 1.3; reset_views' EXIT
osascript -e 'tell application "UnrealEditor" to activate' >/dev/null 2>&1 || true

step "1/8 ON THIS DAY crawl (June 19, 2016): at rest, then moving at $SPEED px/s"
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

step "2/8 Rolling digits on the score bug: 89 -> 92 (Game 7, Irving's three)"
check_call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/g7.py" bug --moment 5)"
check_call "$BUG" TakeIn '{}'
sleep 2
REG="$(rect "$BUG")"
capture motion-roll-rest 4 "$REG"
check_call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/g7.py" bug --moment 6)"
capture motion-roll 10 "$REG"
compare motion-roll-rest motion-roll 0.6 - "rolling digits"

step "3/8 Card swing-in with row reveals (photo finish), and its light sweep"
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

step "4/8 Lower third TAKE with its light sweep (Game 7, The Shot)"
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

# transform <object> <to> <back> <name>: frames at rest, then during the morph (no smearing, no doubling), then a
# frame check part-way through a second run (every string at least the minimum size mid-transform).
transform() {
  local obj="$1" to="$2" back="$3" name="$4" reg
  reg="$(rect "$obj")"
  capture "motion-$name-rest" 4 "$reg"
  check_call "$obj" Transform "$(json 'dict(View=a[0])' "$to")"
  sleep 0.2
  capture "motion-$name" 14 "$reg"
  compare "motion-$name-rest" "motion-$name" 0.8 1.2 "$name transform"
  sleep 1.5
  check_call "$obj" Transform "$(json 'dict(View=a[0])' "$back")"
  sleep 0.8
  CC_ANY_FRAME=1 bash "$HERE/check_frame.sh" "motion-$name-mid" any || bad "$name: frame mid-transform"
  sleep 1.5
}

step "5/8 Shot chart transform, Kobe's 81: shots -> zones (markers glide, rings grow, counts count up)"
clear_all; sleep 1.3
check_call "$SHOT" UpdateShotChart "$(python3 -I "$HERE/replay_shotchart.py" --payload-period 4)"
check_call "$SHOT" TakeIn '{}'
sleep 2
transform "$SHOT" Zones Shots shot
check_call "$SHOT" TakeOut '{}'; sleep 1.3

step "6/8 Pass chart transform, Mahomes: zone grid -> short / medium / deep"
check_call "$PASS_" UpdatePassChart "$(python3 -I "$HERE/rams_chiefs.py" pass --qb mahomes --final)"
check_call "$PASS_" TakeIn '{}'
sleep 2
transform "$PASS_" Depth Grid pass
check_call "$PASS_" TakeOut '{}'; sleep 1.3

step "7/8 Spray chart transform, World Series Game 1: balls in play -> totals by hit type"
check_call "$SPRAY" UpdateSprayChart "$(python3 -I "$HERE/ws_g1.py" spray --team both)"
check_call "$SPRAY" TakeIn '{}'
sleep 2
transform "$SPRAY" Totals Balls spray
check_call "$SPRAY" TakeOut '{}'; sleep 1.3

step "8/8 Leader tower -> photo finish, Daytona 500: the top four fly into the card"
check_call "$TOWER" UpdateLeaderTower "$(python3 -I "$HERE/daytona16.py" tower --final)"
check_call "$CARD" UpdatePhotoFinish "$(python3 -I "$HERE/daytona16.py" finish)"
check_call "$TOWER" TakeIn '{}'
sleep 2
# The region the rows cross: from the tower's left edge to the card's right edge, over both. At rest: the tower and
# the card both on air (the same rows on each, as mid-flight), then the card goes and the rows fly into it.
check_call "$CARD" TakeIn '{}'
sleep 2
capture motion-fly-rest 4 "96,156,1728,630"
check_call "$CARD" TakeOut '{}'
sleep 1.3
check_call "$TOWER" Transform '{"View": "Finish"}'
sleep 0.9
capture motion-fly 14 "96,156,1728,630"
compare motion-fly-rest motion-fly 0.8 1.2 "rows flying into the card"
sleep 2
check_call "$CARD" TakeOut '{}'; sleep 1.3
check_call "$TOWER" Transform '{"View": "Rows"}'
check_call "$TOWER" TakeIn '{}'
sleep 2
check_call "$TOWER" Transform '{"View": "Finish"}'
sleep 1.4
CC_ANY_FRAME=1 bash "$HERE/check_frame.sh" motion-fly-mid any || bad "rows flying: frame mid-flight"
sleep 2.5

finish
