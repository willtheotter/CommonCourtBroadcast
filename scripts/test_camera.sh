#!/usr/bin/env bash
# Steps the CC Camera Rig through its moves via Remote Control (127.0.0.1 only), reading values back and checking
# the editor log; captures a frame mid-move (to look at) and checks the frame once the camera is back. Ends PASS or
# FAILED. The peak of each move is judged too (every on-air graphic inside title safe). Uses Game 7 (data/classics/nba_finals_2016_g7.json) on the score bug and Kobe's 81 on the shot chart.
#
#   scripts/test_camera.sh
#
# Unreal must be open, in front (a background editor runs slow), with level Main loaded, a CC Camera Rig placed
# (docs/CAMERA.md) and the score bug, shot chart and photo finish placed.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-1}"

rc_up || exit 1
RIG="$(find_actor CCCameraRig)" || exit 1
BUG="$(find_actor CCScoreBug)" || exit 1
CHART="$(find_actor CCShotChart)" || exit 1
CARD="$(find_actor CCPhotoFinish)" || exit 1
echo "Camera rig: $RIG"
FC=/Script/CommonCourtBroadcast.Default__CCFrameCheck

move() { check_call "$RIG" CameraMove "$(json 'dict(Preset=a[0], Focus=a[1])' "$1" "${2:-}")"; }
# The peak of a move, judged as it is: every on-air graphic inside title safe, no overlaps, no stray ink.
peak() { CC_ANY_FRAME=1 bash "$HERE/check_frame.sh" "$1" any || bad "peak frame $1"; }
at_rest() { expect "$RIG" CurrentPreset Program; expect "$RIG" bOnProgramFrame True; }
cleanup() { rc_call "$RIG" CameraMove '{"Preset":"Program","Focus":""}' >/dev/null 2>&1 || true
            rc_call "$BUG" SetDataDelayed '{"bDelayed": false}' >/dev/null 2>&1 || true; }
trap cleanup EXIT
log_mark

step "1/7 Program: the camera on the program frame; only the score bug on air (Game 7 final, CLE 93-89)"
for g in CCTicker CCLowerThird CCStatCard CCShotChart CCQBDuel CCPassChart CCPitchSequence CCSprayChart CCLeaderTower CCPhotoFinish CCFootballBug CCBaseballBug; do
  obj="$(find_actor "$g" 2>/dev/null)" && rc_call "$obj" TakeOut '{}' >/dev/null 2>&1 || true
done
check_call "$RIG" Program '{}'
at_rest
check_call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/g7.py" bug --moment 9)"
check_call "$BUG" TakeIn '{}'
sleep 1.5
echo "  program frame: $(read_prop "$RIG" ProgramLocation) / $(read_prop "$RIG" ProgramRotation)"
bash "$HERE/check_frame.sh" camera-program CCScoreBug_1 || bad "program frame check"

step "2/7 PushIn on the score bug: a slow push (4 s), a hold (2 s), back (2 s); the bug sits on the title-safe corner, so it grows from that corner (96,54) and stays inside"
move PushIn CCScoreBug_1
expect "$RIG" CurrentPreset PushIn
expect "$RIG" CurrentFocus CCScoreBug_1
expect "$RIG" bOnProgramFrame False
expect "$RIG" PushAnchor "96,54"
sleep 4.5
peak camera-push
sleep 4
at_rest
bash "$HERE/check_frame.sh" camera-push-back CCScoreBug_1 || bad "frame after the push"

step "2b PushIn on the lower third with the bug and ticker on air: the others ride with the camera (stay put on screen); the lower third grows, clear of the ticker"
TICK="$(find_actor CCTicker)"; LOWER="$(find_actor CCLowerThird)"
check_call "$TICK" UpdateCrawl "$(python3 -I "$HERE/on_this_day.py" 06-19)"
check_call "$LOWER" UpdateLowerThird '{"Headline":"LEBRON JAMES","Subtitle":"THE BLOCK · 1:50, 4TH QUARTER","Tag":"REPLAY","AccentColor":""}'
check_call "$TICK" TakeIn '{}'
check_call "$LOWER" TakeIn '{}'
sleep 1.5
bug_rect="$(read_prop "$BUG" CanvasRect)"
move PushIn CCLowerThird_1
sleep 4.5
peak camera-push-lower
expect "$BUG" CanvasRect "$bug_rect"
sleep 4
at_rest
check_call "$LOWER" TakeOut '{}'
check_call "$TICK" TakeOut '{}'
sleep 1.5

step "3/7 Program mid-move: straight back at once"
move PushIn CCScoreBug_1
sleep 1
check_call "$RIG" Program '{}'
at_rest
bash "$HERE/check_frame.sh" camera-cut-back CCScoreBug_1 || bad "frame after Program"

step "4/7 PushIn while the bug is DATA DELAYED: the move runs, the bug holds what it shows"
check_call "$BUG" SetDataDelayed '{"bDelayed": true}'
move PushIn CCScoreBug_1
expect "$RIG" CurrentPreset PushIn
sleep 2
check_call "$RIG" Program '{}'
check_call "$BUG" SetDataDelayed '{"bDelayed": false}'
at_rest

step "5/7 OrbitCourt around Kobe's 81 shot chart: out 8 degrees and back over 8 s; the court stays put"
check_call "$BUG" TakeOut '{}'
check_call "$CHART" UpdateShotChart "$(python3 -I "$HERE/replay_shotchart.py" --payload-period 4)"
check_call "$CHART" TakeIn '{}'
sleep 2.5
move OrbitCourt
expect "$RIG" CurrentPreset OrbitCourt
sleep 3.8
peak camera-orbit
sleep 5
at_rest
bash "$HERE/check_frame.sh" camera-orbit-back CCShotChart || bad "frame after the orbit"

step "6/7 Refused moves change nothing"
check_call "$CHART" TakeOut '{}'
check_call "$CARD" TakeOut '{}'
sleep 1.2
move Zoom
move PushIn NoSuchGraphic
move PushIn "$(printf 'CCScoreBugWithAVeryLongNameThatGoesOnAndOn%.0s' 1 2 3 4 5)"
move PushIn CCPhotoFinish_1
move OrbitCourt
at_rest
sleep 1   # the log is written a moment later
expect_log LogCCCamera "CameraMove refused: unknown preset 'Zoom'" "unknown preset refused"
expect_log LogCCCamera "CameraMove refused: no graphic named 'NoSuchGraphic'" "unknown focus refused"
expect_log LogCCCamera "CameraMove refused: no graphic named 'CCScoreBugWithAVeryLongNameThatGoesOnAndOnCCScoreBugWithAVer'" "long focus name refused, cut to 60 in the log"
expect_log LogCCCamera "CameraMove refused: CCPhotoFinish_1 is not on air" "off-air focus refused"
expect_log LogCCCamera "CameraMove refused: OrbitCourt needs the shot chart on air" "orbit without the chart refused"

step "7/7 PushIn on the frame centre (no focus), then Program; the frame is clean"
check_call "$BUG" TakeIn '{}'
sleep 1.2
move PushIn
expect "$RIG" CurrentFocus ""
sleep 2
check_call "$RIG" Program '{}'
at_rest
bash "$HERE/check_frame.sh" camera-end CCScoreBug_1 || bad "final frame"
expect_log LogCCCamera "CameraMove PushIn on CCScoreBug_1" "push logged"
expect_log LogCCCamera "CameraMove OrbitCourt" "orbit logged"
expect_log LogCCCamera "CameraMove Program" "program logged"

finish
