#!/usr/bin/env bash
# Steps the spray chart through 10 states, DELAY seconds apart, via Remote Control (127.0.0.1 only), reading
# values back after each and checking the editor log. Ends PASS or FAILED.
# Balls in play come from data/classics/ws_2024_g1.json through scripts/ws_g1.py (2024 World Series Game 1,
# Retrosheet); spots are the centres of Retrosheet's hit-location zones. Lines marked "test text" are made-up
# edits of those states, to hit a limit or a refusal.
#
#   scripts/test_spraychart.sh
#   DELAY=5 scripts/test_spraychart.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Spray Chart placed (docs/SPRAYCHART.md).
# TAKE puts it in the card slot, so it takes any other card out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCSprayChart)" || exit 1
echo "Spray chart: $OBJ"

CREDIT='The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested parties may contact Retrosheet at "www.retrosheet.org".'
state() { python3 -I "$HERE/ws_g1.py" spray "$@"; }
send() { check_call "$OBJ" UpdateSprayChart "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); $code; print(json.dumps(s))"; }
# markers SINGLE DOUBLE TRIPLE HOMERUN OPEN
markers() {
  expect "$OBJ" MarkersSingle "$1"; expect "$OBJ" MarkersDouble "$2"; expect "$OBJ" MarkersTriple "$3"
  expect "$OBJ" MarkersHomeRun "$4"; expect "$OBJ" MarkersOpen "$5"
}

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/10 CLEAR, both teams through Stanton's home run (top 6), TAKE: 28 balls, his HR outlined past the fence"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state --team both --through "Giancarlo Stanton" --inning 6)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Card
expect "$OBJ" bInTitleSafe True
expect "$OBJ" CanvasRect "1224,56,600,804"   # the docs' placement, rotation Z -90 (0 would put it edge-on: width 0)
echo "  $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownTitle "ALL BATTERS"
expect "$OBJ" ShownCounts "28|4|0|2|1|21"
expect "$OBJ" ShownLatestBall "Giancarlo Stanton|HR|7LD"
expect "$OBJ" ShownCredit "$CREDIT"
markers 4 0 2 1 21
sleep "$DELAY"

step "2/10 LAD batters, whole game: 32 balls in play, 7 hits"
send "$(state --team LAD)"
expect "$OBJ" ShownTitle "LAD BATTERS"
expect "$OBJ" ShownCounts "32|2|2|2|1|25"
expect "$OBJ" ShownLatestBall ""
markers 2 2 2 1 25
sleep "$DELAY"

step "3/10 Filter: Freddie Freeman only: 5 balls (a triple, the slam, 3 outs)"
send "$(state --team LAD --batter "Freddie Freeman")"
expect "$OBJ" ShownTitle "FREDDIE FREEMAN"
expect "$OBJ" ShownCounts "5|0|0|1|1|3"
markers 0 0 1 1 3
sleep "$DELAY"

step "4/10 DATA DELAYED, then both teams through the slam arrives: Freeman's 5 must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(state --team both --through "Freddie Freeman" --inning 10)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" BallsValue 59
expect "$OBJ" ShownTitle "FREDDIE FREEMAN"
expect "$OBJ" ShownCounts "5|0|0|1|1|3"
sleep "$DELAY"

step "5/10 Data restored: all 59 balls, the slam outlined (zone 9D, drawn past the fence)"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownTitle "ALL BATTERS"
expect "$OBJ" ShownCounts "59|10|3|2|2|42"
expect "$OBJ" ShownLatestBall "Freddie Freeman|HR|9D"
expect "$OBJ" ShownNoLocation 0
markers 10 3 2 2 42
expect "$OBJ" LabelsNotDrawn 0
sleep "$DELAY"

step "6/10 No location (test text: one ball's spot blanked): counted, not placed; NO LOCATION 1"
send "$(edit 'b = s["Balls"][0].split("|"); b[2] = b[3] = ""; s["Balls"][0] = "|".join(b)' --team both --through "Freddie Freeman" --inning 10)"
expect "$OBJ" ShownCounts "59|10|3|2|2|42"
expect "$OBJ" ShownNoLocation 1
markers 10 3 2 2 41
sleep "$DELAY"

step "7/10 Refused (test text): a missing ball, result '4B', angle without depth, angle 90, a single too many, no credit"
send "$(edit 's["Balls"].pop()' --team both)"
send "$(edit 's["Balls"][0] = s["Balls"][0].replace("|OUT|", "|4B|")' --team both)"
send "$(edit 'b = s["Balls"][1].split("|"); b[3] = ""; s["Balls"][1] = "|".join(b)' --team both)"
send "$(edit 'b = s["Balls"][2].split("|"); b[2] = "90"; s["Balls"][2] = "|".join(b)' --team both)"
send "$(edit 's["Singles"] += 1' --team both)"
send "$(edit 's["Credit"] = " "' --team both)"
expect "$OBJ" ShownCounts "59|10|3|2|2|42"
expect "$OBJ" ShownNoLocation 1
sleep "$DELAY"

step "8/10 A batter with no balls in play (test text): empty field, all counts 0"
send "$(edit 's.update(Batter="Nobody Here", BIP=0, Singles=0, Doubles=0, Triples=0, HomeRuns=0)' --team both)"
expect "$OBJ" ShownTitle "NOBODY HERE"
expect "$OBJ" ShownCounts "0|0|0|0|0|0"
markers 0 0 0 0 0
sleep "$DELAY"

step "9/10 NYY batters, whole game: 27 balls, Stanton's HR"
send "$(state --team NYY)"
expect "$OBJ" ShownTitle "NYY BATTERS"
expect "$OBJ" ShownCounts "27|8|1|0|1|17"
markers 8 1 0 1 17
sleep "$DELAY"

step "10/10 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" ShownCounts "27|8|1|0|1|17"

step "Editor log since the test started"
log_since 'LogCCSprayChart|LogCCGraphics: .*CCSprayChart' | sed 's/^/  /'
expect_log LogCCSprayChart 'UpdateSprayChart received while data is delayed' "update held while delayed"
expect_log LogCCSprayChart 'UpdateSprayChart refused: balls don'"'"'t add up to the totals: plotted 58 + no location 0 = 58 BIP' "missing ball refused"
expect_log LogCCSprayChart 'has a result that isn'"'"'t 1B, 2B, 3B, HR, OUT, FC or E; dropped.' "bad result dropped"
expect_log LogCCSprayChart 'has an angle or a depth but not both; dropped.' "half a location dropped"
expect_log LogCCSprayChart 'has an angle that isn'"'"'t a number from -60 to 60; dropped.' "angle 90 dropped"
expect_log LogCCSprayChart 'totals 59 BIP, 11 1B' "a single too many refused"
expect_log LogCCSprayChart 'UpdateSprayChart refused: Credit is empty' "no credit refused"

finish
