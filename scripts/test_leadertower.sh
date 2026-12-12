#!/usr/bin/env bash
# Steps the leader tower through 10 states, DELAY seconds apart, via Remote Control (127.0.0.1 only), reading
# values back after each and checking the editor log. Ends PASS or FAILED.
# States come from data/classics/daytona500_2016.json through scripts/daytona16.py (2016 Daytona 500, Wikipedia,
# CC BY-SA 4.0). Lines marked "test text" are made-up edits of those states, to hit a limit or a refusal.
#
#   scripts/test_leadertower.sh
#   DELAY=5 scripts/test_leadertower.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Leader Tower placed (docs/LEADERTOWER.md).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCLeaderTower)" || exit 1
echo "Leader tower: $OBJ"

CREDIT='Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0'
state() { python3 -I "$HERE/daytona16.py" tower "$@"; }
send() { check_call "$OBJ" UpdateLeaderTower "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); r=s['Rows']; $code; print(json.dumps(s))"; }

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/10 CLEAR, laps led through lap 57, TAKE: five leaders, Hamlin (leading lap 57) outlined"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state --lap 57)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Tower
expect "$OBJ" CanvasRect "96,256,400,530"   # the docs' placement, rotation Z -90
expect "$OBJ" bInTitleSafe True
echo "  $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownTitle "DAYTONA 500"
expect "$OBJ" ShownKicker "LAP 57/200 · LAPS LED"
expect "$OBJ" ShownRows '["1|11|DENNY HAMLIN|34 LAPS", "2|88|DALE EARNHARDT JR.|15 LAPS", "3|18|KYLE BUSCH|4 LAPS", "4|24|CHASE ELLIOTT|3 LAPS", "5|31|RYAN NEWMAN|1 LAP"]'
expect "$OBJ" ShownPage "1-5 OF 5"
expect "$OBJ" ShownHighlight 11
expect "$OBJ" ShownLeadChanges 5
expect "$OBJ" ShownTag REPLAY
expect "$OBJ" ShownCredit "$CREDIT"
sleep "$DELAY"

step "2/10 Lap 199: Kenseth leading (40 laps led), 19 lead changes, 15 leaders on two pages"
send "$(state --lap 199)"
expect "$OBJ" ShownKicker "LAP 199/200 · LAPS LED"
expect "$OBJ" ShownHighlight 20
expect "$OBJ" ShownLeadChanges 19
expect "$OBJ" ShownPage "1-10 OF 15"
sleep "$DELAY"

step "3/10 The finish, page 1: LEADER, +0.010 exactly, then blanks (no other gaps in the data)"
send "$(state --final)"
expect "$OBJ" ShownKicker "FINAL · RUNNING ORDER"
expect "$OBJ" ShownRows '["1|11|DENNY HAMLIN|LEADER", "2|78|MARTIN TRUEX JR.|+0.010", "3|18|KYLE BUSCH|", "4|4|KEVIN HARVICK|", "5|19|CARL EDWARDS|", "6|22|JOEY LOGANO|", "7|42|KYLE LARSON|", "8|7|REGAN SMITH|", "9|3|AUSTIN DILLON|", "10|41|KURT BUSCH|"]'
expect "$OBJ" ShownPage "1-10 OF 40"
expect "$OBJ" ShownHighlight 11
expect "$OBJ" ShownLeadChanges 20
sleep "$DELAY"

step "4/10 Page 4: laps down; Robert Richardson Jr. (21 characters) trims at a word"
send "$(state --final --page 3)"
expect "$OBJ" ShownRows '["31|32|BOBBY LABONTE|", "32|13|CASEY MEARS|+1 LAP", "33|15|CLINT BOWYER|+1 LAP", "34|16|GREG BIFFLE|+2 LAPS", "35|10|DANICA PATRICK|+16 LAPS", "36|88|DALE EARNHARDT JR.|+31 LAPS", "37|24|CHASE ELLIOTT|+40 LAPS", "38|26|ROBERT RICHARDSON|+65 LAPS", "39|34|CHRIS BUESCHER|+109 LAPS", "40|93|MATT DIBENEDETTO|+109 LAPS"]'
expect "$OBJ" ShownPage "31-40 OF 40"
expect "$OBJ" ShownHighlight ""
sleep "$DELAY"

step "5/10 DATA DELAYED, then page 2 arrives: page 4 must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(state --final --page 1)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" ShownPage "31-40 OF 40"
sleep "$DELAY"

step "6/10 Data restored: page 2"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownPage "11-20 OF 40"
sleep "$DELAY"

step "7/10 Refused (test text): a tie (+0.000), gap and laps down, bad gap, repeated position, repeated car, page 4, lap 201, mode TOP, no credit"
send "$(edit 'r[1] = r[1].replace("|0.010|", "|0.000|")' --final)"
send "$(edit 'r[31] = "32|13|Casey Mears|0.5|1|"' --final)"
send "$(edit 'r[1] = r[1].replace("|0.010|", "|abc|")' --final)"
send "$(edit 'r[2] = "2" + r[2][1:]' --final)"
send "$(edit 'r[2] = r[2].replace("|18|", "|11|")' --final)"
send "$(edit 's["Page"] = 4' --final)"
send "$(edit 's["Lap"] = 201' --final)"
send "$(edit 's["Mode"] = "TOP"' --final)"
send "$(edit 's["Credit"] = " "' --final)"
expect "$OBJ" ShownPage "11-20 OF 40"
sleep "$DELAY"

step "8/10 A long name (test text): Bartholomew Montgomery-Smith III trims to a word"
send "$(edit 'r[0] = "1|11|Bartholomew Montgomery-Smith III|||95"' --final)"
expect "$OBJ" ShownRows '["1|11|BARTHOLOMEW|LEADER", "2|78|MARTIN TRUEX JR.|+0.010", "3|18|KYLE BUSCH|", "4|4|KEVIN HARVICK|", "5|19|CARL EDWARDS|", "6|22|JOEY LOGANO|", "7|42|KYLE LARSON|", "8|7|REGAN SMITH|", "9|3|AUSTIN DILLON|", "10|41|KURT BUSCH|"]'
sleep "$DELAY"

step "9/10 Lap 0: nobody has led yet: NO ROWS"
send "$(state --lap 0)"
expect "$OBJ" ShownRows '[]'
expect "$OBJ" ShownPage ""
expect "$OBJ" ShownKicker "LAP 0/200 · LAPS LED"
sleep "$DELAY"

step "10/10 The finish again, CLEAR then TAKE"
send "$(state --final)"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" ShownPage "1-10 OF 40"

step "Editor log since the test started"
log_since 'LogCCLeaderTower|LogCCGraphics: .*CCLeaderTower' | sed 's/^/  /'
expect_log LogCCLeaderTower 'Driver "Robert Richardson Jr." is 21 characters; trimmed to "Robert Richardson"' "long name trimmed at a word"
expect_log LogCCLeaderTower 'UpdateLeaderTower received while data is delayed' "update held while delayed"
expect_log LogCCLeaderTower 'gap "0.000" is not a number of seconds above 0' "a tie refused"
expect_log LogCCLeaderTower 'has a gap and laps down' "gap and laps down refused"
expect_log LogCCLeaderTower 'gap "abc" is not a number of seconds above 0' "bad gap refused"
expect_log LogCCLeaderTower 'with position 3' "repeated position refused"
expect_log LogCCLeaderTower 'car number "11" is not 1-3 digits or is repeated' "repeated car refused"
expect_log LogCCLeaderTower 'page 4 is not 0-3' "page out of range refused"
expect_log LogCCLeaderTower 'lap 201 of 200 is not' "lap past the distance refused"
expect_log LogCCLeaderTower 'Mode "TOP" is not ORDER or LED' "bad mode refused"
expect_log LogCCLeaderTower 'UpdateLeaderTower refused: Credit is empty' "no credit refused"
expect_log LogCCLeaderTower 'Driver "Bartholomew Montgomery-Smith III" is 32 characters; trimmed to "Bartholomew"' "test-text long name trimmed"

finish
