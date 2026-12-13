#!/usr/bin/env bash
# Steps the pitch sequence card through 10 states, DELAY seconds apart, via Remote Control (127.0.0.1 only), reading
# values back after each and checking the editor log. Ends PASS or FAILED.
# At-bats come from data/classics/ws_2024_g1.json through scripts/ws_g1.py (2024 World Series Game 1, Retrosheet).
# Lines marked "test text" are made-up edits of those states, to hit a limit or a refusal.
#
#   scripts/test_pitchsequence.sh
#   DELAY=5 scripts/test_pitchsequence.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Pitch Sequence placed (docs/PITCHSEQUENCE.md).
# TAKE puts it in the card slot, so it takes any other card out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCPitchSequence)" || exit 1
echo "Pitch sequence: $OBJ"

CREDIT='The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested parties may contact Retrosheet at "www.retrosheet.org".'
state() { python3 -I "$HERE/ws_g1.py" pitches "$@"; }
send() { check_call "$OBJ" UpdatePitchSequence "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); $code; print(json.dumps(s))"; }
# markers BALL CALLED SWINGING FOUL INPLAY
markers() {
  expect "$OBJ" MarkersBall "$1"; expect "$OBJ" MarkersCalled "$2"; expect "$OBJ" MarkersSwinging "$3"
  expect "$OBJ" MarkersFoul "$4"; expect "$OBJ" MarkersInPlay "$5"
}
SLAM='--at Freddie\ Freeman --inning 10'

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/10 CLEAR, Teoscar Hernandez vs Gerrit Cole (bot 7), first 4 pitches, TAKE: 2-2, no result yet"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state --at "Teoscar Hernandez" --inning 7 --pitch 4)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Card
expect "$OBJ" bInTitleSafe True
expect "$OBJ" CanvasRect "1184,156,640,564"   # the docs' placement, rotation Z -90 (0 would put it edge-on: width 0)
echo "  $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownBatter "Teoscar Hernandez"
expect "$OBJ" ShownPitcher "Gerrit Cole|NYY"
expect "$OBJ" ShownSituation "BOT 7 · 0 OUTS · BASES EMPTY · NYY 2, LAD 1"
expect "$OBJ" ShownPitches '["1|C|CALLED STRIKE|0-1", "2|S|SWINGING STRIKE|0-2", "3|B|BALL|1-2", "4|B|BALL|2-2"]'
expect "$OBJ" ShownCount 2-2
expect "$OBJ" ShownResult ""
expect "$OBJ" ShownCredit "$CREDIT"
markers 2 1 1 0 0
expect "$OBJ" ShownTracker "B2 S2 O0|BALL"   # count tracker: lights for 2-2, no outs, the latest pitch
expect "$OBJ" ZoneMarks 0                    # never a mark inside the zone: no pitch locations in the data
sleep "$DELAY"

step "2/10 The whole at-bat: 8 pitches, two fouls with two strikes keep it 2-2, then 3-2 and a single"
send "$(state --at "Teoscar Hernandez" --inning 7)"
expect "$OBJ" ShownPitches '["1|C|CALLED STRIKE|0-1", "2|S|SWINGING STRIKE|0-2", "3|B|BALL|1-2", "4|B|BALL|2-2", "5|F|FOUL|2-2", "6|F|FOUL|2-2", "7|B|BALL|3-2", "8|X|IN PLAY|3-2"]'
expect "$OBJ" ShownCount 3-2
expect "$OBJ" ShownResult "SINGLE TO CF"
markers 3 1 1 2 1
expect "$OBJ" ShownTracker "B3 S2 O0|IN PLAY"
sleep "$DELAY"

step "3/10 Austin Wells vs Blake Treinen (top 10): strikeout looking, 1-3"
send "$(state --at "Austin Wells" --inning 10)"
expect "$OBJ" ShownPitcher "Blake Treinen|LAD"
expect "$OBJ" ShownCount 1-3
expect "$OBJ" ShownResult "STRIKEOUT LOOKING"
markers 1 2 0 1 0
expect "$OBJ" ShownTracker "B1 S2 O2|CALLED STRIKE"   # strike three: two lights (the result says the rest); 2 outs before
sleep "$DELAY"

step "4/10 DATA DELAYED, then the slam arrives: Wells must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(eval state $SLAM)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" BatterValue "Freddie Freeman"
expect "$OBJ" ShownBatter "Austin Wells"
sleep "$DELAY"

step "5/10 Data restored: Freeman vs Nestor Cortes, bases loaded, first pitch in play: HOME RUN"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownBatter "Freddie Freeman"
expect "$OBJ" ShownPitcher "Nestor Cortes|NYY"
expect "$OBJ" ShownSituation "BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2"
expect "$OBJ" ShownPitches '["1|X|IN PLAY|0-0"]'
expect "$OBJ" ShownResult "HOME RUN · 4 RUNS SCORE"
markers 0 0 0 0 1
expect "$OBJ" ShownTracker "B0 S0 O2|IN PLAY"
sleep "$DELAY"

step "6/10 Max Muncy (bot 7): two balls, then hit by pitch"
send "$(state --at "Max Muncy" --inning 7)"
expect "$OBJ" ShownCount 2-0
expect "$OBJ" ShownResult "HIT BY PITCH"
markers 2 0 0 0 1
sleep "$DELAY"

step "7/10 Refused (test text): unknown code, a pitch after the in-play, wrong count, no pitcher, no credit"
send "$(edit 's["Pitches"][0] = "Z"' --at "Max Muncy" --inning 7)"
send "$(edit 's["Pitches"].append("B")' --at "Max Muncy" --inning 7)"
send "$(edit 's["Count"] = "3-0"' --at "Max Muncy" --inning 7)"
send "$(edit 's["Pitcher"] = ""' --at "Max Muncy" --inning 7)"
send "$(edit 's["Credit"] = " "' --at "Max Muncy" --inning 7)"
send "$(edit 's["Outs"] = 3' --at "Max Muncy" --inning 7)"
expect "$OBJ" ShownBatter "Max Muncy"
expect "$OBJ" ShownCount 2-0
sleep "$DELAY"

step "8/10 Freeman stepping in, no pitches yet: NO PITCHES YET, 0-0, no result"
send "$(eval state $SLAM --pitch 0)"
expect "$OBJ" ShownPitches '[]'
expect "$OBJ" ShownCount 0-0
expect "$OBJ" ShownResult ""
markers 0 0 0 0 0
expect "$OBJ" ShownTracker "B0 S0 O2|FIRST PITCH TO COME"
sleep "$DELAY"

step "9/10 A long at-bat (test text: 2 strikes, 15 fouls, in play = 18 pitches): 16 rows, +2 MORE"
send "$(edit 's.update(Pitches=["C", "S"] + ["F"] * 15 + ["X"], Count="0-2", Result="")' --at "Max Muncy" --inning 7)"
expect "$OBJ" ShownCount 0-2
expect "$OBJ" RowsNotDrawn 2
markers 0 1 1 14 0
expect "$OBJ" ShownTracker ""   # the rows need both columns: no tracker
sleep "$DELAY"

step "10/10 The slam again, CLEAR then TAKE"
send "$(eval state $SLAM)"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" ShownResult "HOME RUN · 4 RUNS SCORE"

step "Editor log since the test started"
log_since 'LogCCPitchSequence|LogCCGraphics: .*CCPitchSequence' | sed 's/^/  /'
expect_log LogCCPitchSequence 'UpdatePitchSequence received while data is delayed' "update held while delayed"
expect_log LogCCPitchSequence 'pitch 1 "Z" is not a known pitch code' "unknown code refused"
expect_log LogCCPitchSequence 'pitch 4 comes after the at-bat was over (2-0)' "pitch after the end refused"
expect_log LogCCPitchSequence 'Count "3-0" doesn'"'"'t match the pitches (they make 2-0)' "wrong count refused"
expect_log LogCCPitchSequence 'UpdatePitchSequence refused: Pitcher is empty' "no pitcher refused"
expect_log LogCCPitchSequence "Outs 3 isn't 0-2" "outs out of range refused"
expect_log LogCCPitchSequence 'UpdatePitchSequence refused: Credit is empty' "no credit refused"

finish
