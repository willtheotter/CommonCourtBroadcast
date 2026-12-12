#!/usr/bin/env bash
# Steps the baseball score bug through 12 states, DELAY seconds apart, via Remote Control (127.0.0.1 only),
# reading values back after each and checking the editor log. Ends PASS or FAILED.
# Game moments come from data/classics/ws_2024_g1.json through scripts/ws_g1.py (2024 World Series Game 1,
# Retrosheet). Lines marked "test text" are made up to hit a limit or a refusal; the long names are the teams'
# full names, typed here. Teams read NYY and LAD: the data's NYA and LAN mapped by data/onair_codes.json.
#
#   scripts/test_baseballbug.sh
#   DELAY=5 scripts/test_baseballbug.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Baseball Bug placed (docs/BASEBALLBUG.md).
# TAKE puts it in the bug slot, so it takes any other bug out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCBaseballBug)" || exit 1
echo "Baseball bug: $OBJ"

# moment <ws_g1.py bug args>: sends that moment of the game
moment() { check_call "$OBJ" UpdateBaseballBug "$(python3 -I "$HERE/ws_g1.py" bug "$@")"; }
# custom <python dict edits over s, the moment before Freeman's slam>: sends a hand-edited state (test text)
custom() { check_call "$OBJ" UpdateBaseballBug "$(python3 -I "$HERE/ws_g1.py" bug --before "Freddie Freeman" --inning 10 | python3 -I -c "import json,sys; s=json.load(sys.stdin); s.update($1); print(json.dumps(s))")"; }
# shows AWAY AWAYRUNS HOME HOMERUNS INNINGLINE COUNT OUTS BASES TAG
shows() {
  expect "$OBJ" ShownAway "$1"; expect "$OBJ" ShownAwayRuns "$2"
  expect "$OBJ" ShownHome "$3"; expect "$OBJ" ShownHomeRuns "$4"
  expect "$OBJ" ShownInningLine "$5"; expect "$OBJ" ShownCount "$6"
  expect "$OBJ" ShownOuts "$7"; expect "$OBJ" ShownBases "$8"; expect "$OBJ" ShownTag "$9"
}

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/12 CLEAR, set before the first pitch (NYY 0, LAD 0, top 1, 0-0, nobody on), TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
moment --first-pitch
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Bug
expect "$OBJ" bInTitleSafe True
echo "  canvas rect: $(read_prop "$OBJ" CanvasRect); $(read_prop "$OBJ" LastTakeIn)"
shows NYY 0 LAD 0 "TOP 1" "0-0" "0 OUTS" "" REPLAY
sleep "$DELAY"

step "2/12 Top 6, before Stanton's deciding pitch: 1-2, one out, Soto on first; LAD leads 1-0"
moment --before "Giancarlo Stanton" --inning 6
shows NYY 0 LAD 1 "TOP 6" "1-2" "1 OUT" "1" REPLAY
sleep "$DELAY"

step "3/12 After it: Stanton's home run, NYY 2-1, bases empty, count back to 0-0"
moment --after "Giancarlo Stanton" --inning 6
shows NYY 2 LAD 1 "TOP 6" "0-0" "1 OUT" "" REPLAY
sleep "$DELAY"

step "4/12 Top 10, before Volpe's deciding pitch: 2-2, one out, runners on first and third, 2-2 game"
moment --before "Anthony Volpe" --inning 10
shows NYY 2 LAD 2 "TOP 10" "2-2" "1 OUT" "1,3" REPLAY
sleep "$DELAY"

step "5/12 After Wells strikes out (third out): the bug moves to the bottom of the 10th, NYY 3-2"
moment --after "Austin Wells" --inning 10
shows NYY 3 LAD 2 "BOT 10" "0-0" "0 OUTS" "" REPLAY
sleep "$DELAY"

step "6/12 Bottom 10, before Freeman's first pitch: bases loaded, two outs, 0-0"
moment --before "Freddie Freeman" --inning 10
shows NYY 3 LAD 2 "BOT 10" "0-0" "2 OUTS" "1,2,3" REPLAY
sleep "$DELAY"

step "7/12 DATA DELAYED, then the grand slam arrives: LAD 6 must NOT show; count dims, caption on"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
moment --after "Freddie Freeman" --inning 10
expect "$OBJ" bDataDelayed True
expect "$OBJ" HomeRunsValue 6
expect "$OBJ" StatusValue "FINAL/10"
shows NYY 3 LAD 2 "BOT 10" "0-0" "2 OUTS" "1,2,3" REPLAY
sleep "$DELAY"

step "8/12 Data restored: FINAL/10, NYY 3, LAD 6; inning, count, outs and bases gone"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
shows NYY 3 LAD 6 "FINAL/10" "" "" "" REPLAY
sleep "$DELAY"

step "9/12 Long names (test text): full team names cut at a word boundary (max 12), one long word cut hard; warnings; title safe"
custom 'dict(AwayName="NEW YORK YANKEES", HomeName="LOS ANGELES DODGERS")'
shows "NEW YORK" 3 "LOS ANGELES" 2 "BOT 10" "0-0" "2 OUTS" "1,2,3" REPLAY
expect "$OBJ" bInTitleSafe True
custom 'dict(HomeName="WASHINGTONIANS")'
expect "$OBJ" ShownHome "WASHINGTONIA"
sleep "$DELAY"

step "10/12 Refused (test text): 3 outs, 4 balls, 3 strikes, half 'middle', inning 100, runs '1O' and '100', empty name"
custom 'dict(Outs=3)'
custom 'dict(Balls=4)'
custom 'dict(Strikes=3)'
custom 'dict(Inning=5, Half="middle")'
custom 'dict(Inning=100)'
custom 'dict(AwayRuns="1O")'
custom 'dict(HomeRuns="100")'
custom 'dict(HomeName="  ")'
shows NYY 3 "WASHINGTONIA" 2 "BOT 10" "0-0" "2 OUTS" "1,2,3" REPLAY
sleep "$DELAY"

step "11/12 No tag (test text): REPLAY block gone; then the final, tag back"
custom 'dict(Tag="")'
expect "$OBJ" ShownTag ""
moment --final
shows NYY 3 LAD 6 "FINAL/10" "" "" "" REPLAY
sleep "$DELAY"

step "12/12 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
shows NYY 3 LAD 6 "FINAL/10" "" "" "" REPLAY

step "Editor log since the test started"
log_since 'LogCCBaseballBug|LogCCGraphics: .*CCBaseballBug' | sed 's/^/  /'
expect_log LogCCBaseballBug 'UpdateBaseballBug received while data is delayed' "update held while delayed"
expect_log LogCCBaseballBug 'AwayName "NEW YORK YANKEES" is 16 characters; trimmed to "NEW YORK"' "away name trim warning"
expect_log LogCCBaseballBug 'HomeName "WASHINGTONIANS" is 14 characters; trimmed to "WASHINGTONIA"' "one long word: hard cut"
expect_log LogCCBaseballBug 'HomeName "LOS ANGELES DODGERS" is 19 characters; trimmed to "LOS ANGELES"' "home name trim warning"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: Outs 3 is not 0-2' "3 outs refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: count 4-0' "4 balls refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: count 0-3' "3 strikes refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: inning 5 has Half "middle"' "bad half refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: Inning 100 is not 0-99' "inning 100 refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: runs "1O"' "bad runs refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: runs "100"' "runs over 99 refused"
expect_log LogCCBaseballBug 'UpdateBaseballBug refused: HomeName is empty' "empty name refused"

finish
