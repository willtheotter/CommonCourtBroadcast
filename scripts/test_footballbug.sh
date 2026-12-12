#!/usr/bin/env bash
# Steps the football score bug through 11 states, DELAY seconds apart, via Remote Control (127.0.0.1 only),
# reading values back after each and checking the editor log. Ends PASS or FAILED.
# Game moments come from data/classics/rams_chiefs_2018.json through scripts/rams_chiefs.py (Rams 54, Chiefs 51,
# nflverse play-by-play, CC BY 4.0). Lines marked "test text" are made up to hit a limit or a refusal; the long
# names are the teams' full names, typed here. The Rams read LAR: the data's LA mapped by data/onair_codes.json.
#
#   scripts/test_footballbug.sh
#   DELAY=5 scripts/test_footballbug.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Football Bug placed (docs/FOOTBALLBUG.md).
# TAKE puts it in the bug slot, so it takes the basketball score bug out if that is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCFootballBug)" || exit 1
echo "Football bug: $OBJ"

# moment <rams_chiefs.py bug args>: sends that moment of the game
moment() { check_call "$OBJ" UpdateFootballBug "$(python3 -I "$HERE/rams_chiefs.py" bug "$@")"; }
# custom <python dict edits over s, the --after 4:01:56 moment>: sends a hand-edited state (test text)
custom() { check_call "$OBJ" UpdateFootballBug "$(python3 -I "$HERE/rams_chiefs.py" bug --after 4:01:56 | python3 -I -c "import json,sys; s=json.load(sys.stdin); s.update($1); print(json.dumps(s))")"; }
# shows AWAY AWAYSCORE HOME HOMESCORE CLOCKLINE DOWN POSSESSION TAG
shows() {
  expect "$OBJ" ShownAway "$1"; expect "$OBJ" ShownAwayScore "$2"
  expect "$OBJ" ShownHome "$3"; expect "$OBJ" ShownHomeScore "$4"
  expect "$OBJ" ShownClockLine "$5"; expect "$OBJ" ShownDownDistance "$6"
  expect "$OBJ" ShownPossession "$7"; expect "$OBJ" ShownTag "$8"
}

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/11 CLEAR, set before kickoff (KC 0, LAR 0, 1ST 15:00, no down, nobody has the ball), TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
moment --kickoff
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Bug
expect "$OBJ" bInTitleSafe True
echo "  canvas rect: $(read_prop "$OBJ" CanvasRect); $(read_prop "$OBJ" LastTakeIn)"
shows KC 0 LAR 0 "1ST 15:00" "" "" REPLAY
sleep "$DELAY"

step "2/11 Q1 12:06, LAR at the KC 7: 1ST & GOAL, diamond beside LAR"
moment --at 1:12:06
shows KC 0 LAR 0 "1ST 12:06" "1ST & GOAL" home REPLAY
sleep "$DELAY"

step "3/11 Q2 13:34: KC 3RD & 2, diamond moves to KC; LAR leads 16-7"
moment --at 2:13:34
shows KC 7 LAR 16 "2ND 13:34" "3RD & 2" away REPLAY
sleep "$DELAY"

step "4/11 Q3 3:07: LAR 3RD & 9, tied 30-30"
moment --at 3:03:07
shows KC 30 LAR 30 "3RD 3:07" "3RD & 9" home REPLAY
sleep "$DELAY"

step "5/11 Q4 1:56, the snap before Goff to Everett: KC 51, LAR 47, LAR 1ST & 10"
moment --at 4:01:56
shows KC 51 LAR 47 "4TH 1:56" "1ST & 10" home REPLAY
sleep "$DELAY"

step "6/11 DATA DELAYED, then the touchdown arrives: LAR 53 must NOT show; clock dims, caption on"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
moment --after 4:01:56
expect "$OBJ" bDataDelayed True
expect "$OBJ" HomeScoreValue 53
shows KC 51 LAR 47 "4TH 1:56" "1ST & 10" home REPLAY
sleep "$DELAY"

step "7/11 Data restored: LAR 53, 4TH 1:49 (scored with 1:49 left), extra point next: no down, nobody"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
shows KC 51 LAR 53 "4TH 1:49" "" "" REPLAY
sleep "$DELAY"

step "8/11 Long names (full team names): trimmed to 12 with a warning, still in title safe"
custom 'dict(AwayName="KANSAS CITY CHIEFS", HomeName="LOS ANGELES RAMS")'
shows "KANSAS CITY" 51 "LOS ANGELES" 53 "4TH 1:49" "" "" REPLAY
expect "$OBJ" bInTitleSafe True
sleep "$DELAY"

step "9/11 Refused (test text): down 5, 2nd down with no distance, possession 'both', score '5O', empty name"
custom 'dict(Down=5, Distance=3)'
custom 'dict(Down=2, Distance=0)'
custom 'dict(Possession="both")'
custom 'dict(HomeScore="5O")'
custom 'dict(AwayName="  ")'
shows "KANSAS CITY" 51 "LOS ANGELES" 53 "4TH 1:49" "" "" REPLAY
sleep "$DELAY"

step "10/11 No tag (test text): REPLAY block gone; then FINAL, KC 51, LAR 54, tag back"
custom 'dict(Tag="")'
expect "$OBJ" ShownTag ""
moment --final
shows KC 51 LAR 54 FINAL "" "" REPLAY
sleep "$DELAY"

step "11/11 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
shows KC 51 LAR 54 FINAL "" "" REPLAY

step "Editor log since the test started"
log_since 'LogCCFootballBug|LogCCGraphics: .*CCFootballBug' | sed 's/^/  /'
expect_log LogCCFootballBug 'UpdateFootballBug received while data is delayed' "update held while delayed"
expect_log LogCCFootballBug 'AwayName "KANSAS CITY CHIEFS" is 18 characters; trimmed to "KANSAS CITY"' "away name trim warning"
expect_log LogCCFootballBug 'HomeName "LOS ANGELES RAMS" is 16 characters; trimmed to "LOS ANGELES"' "home name trim warning"
expect_log LogCCFootballBug 'UpdateFootballBug refused: Down 5 is not 0-4' "down 5 refused"
expect_log LogCCFootballBug 'UpdateFootballBug refused: 2ND down has distance 0' "no distance refused"
expect_log LogCCFootballBug 'UpdateFootballBug refused: Possession "both"' "bad possession refused"
expect_log LogCCFootballBug 'UpdateFootballBug refused: score "5O"' "bad score refused"
expect_log LogCCFootballBug 'UpdateFootballBug refused: AwayName is empty' "empty name refused"

finish
