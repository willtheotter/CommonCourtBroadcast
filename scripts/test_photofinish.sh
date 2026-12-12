#!/usr/bin/env bash
# Steps the photo finish card through 8 states, DELAY seconds apart, via Remote Control (127.0.0.1 only), reading
# values back after each and checking the editor log. Ends PASS or FAILED.
# States come from data/classics/daytona500_2016.json through scripts/daytona16.py (2016 Daytona 500, Wikipedia,
# CC BY-SA 4.0). Lines marked "test text" are made-up edits of those states, to hit a limit or a refusal.
#
#   scripts/test_photofinish.sh
#   DELAY=5 scripts/test_photofinish.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Photo Finish placed (docs/PHOTOFINISH.md).
# TAKE puts it in the card slot, so it takes any other card out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCPhotoFinish)" || exit 1
echo "Photo finish: $OBJ"

CREDIT='Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0'
NOTE="Gaps behind second aren't in the data."
TOP4='["1|11|DENNY HAMLIN|WINNER|95", "2|78|MARTIN TRUEX JR.|+0.010|2", "3|18|KYLE BUSCH||19", "4|4|KEVIN HARVICK||0"]'
state() { python3 -I "$HERE/daytona16.py" finish "$@"; }
send() { check_call "$OBJ" UpdatePhotoFinish "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); r=s['Rows']; $code; print(json.dumps(s))"; }

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/8 CLEAR, the finish, TAKE: 0.010 SECONDS, Hamlin WINNER (outlined), Truex +0.010, Busch and Harvick with no gap"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Card
expect "$OBJ" CanvasRect "1184,156,640,564"   # the docs' placement, rotation Z -90
expect "$OBJ" bInTitleSafe True
echo "  $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownTitle "DAYTONA 500"
expect "$OBJ" ShownMargin "0.010 SECONDS"
expect "$OBJ" ShownRows "$TOP4"
expect "$OBJ" ShownStat "HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES"
expect "$OBJ" ShownNote "$NOTE"
expect "$OBJ" ShownTag REPLAY
expect "$OBJ" ShownCredit "$CREDIT"
sleep "$DELAY"

step "2/8 Only the top two: no missing gap, so no note"
send "$(state --top 2)"
expect "$OBJ" ShownRows '["1|11|DENNY HAMLIN|WINNER|95", "2|78|MARTIN TRUEX JR.|+0.010|2"]'
expect "$OBJ" ShownNote ""
sleep "$DELAY"

step "3/8 DATA DELAYED, then the top four arrive: the top two must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(state)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" RowsValue 4
expect "$OBJ" ShownNote ""
sleep "$DELAY"

step "4/8 Data restored: the top four"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownRows "$TOP4"
sleep "$DELAY"

step "5/8 Refused (test text): margin 0.000, margin 0.01 vs 0.010, abc, a smaller gap below, winner with a gap, laps led past 200, 5 rows, repeated car, no credit"
send "$(edit 's["Margin"] = "0.000"; r[1] = r[1].replace("|0.010|", "|0.000|")')"
send "$(edit 's["Margin"] = "0.01"')"
send "$(edit 's["Margin"] = "abc"')"
send "$(edit 'r[2] = r[2].replace("||19", "|0.005|19")')"
send "$(edit 'r[0] = r[0].replace("||95", "|0.1|95")')"
send "$(edit 'r[3] = r[3].replace("||0", "||200")')"
send "$(edit 'r.append("5|19|Carl Edwards||0")')"
send "$(edit 'r[3] = r[3].replace("4|4|", "4|18|")')"
send "$(edit 's["Credit"] = " "')"
expect "$OBJ" ShownRows "$TOP4"
sleep "$DELAY"

step "6/8 Gaps for 3rd and 4th (test text, made-up values): shown with +, and the note goes"
send "$(edit 'r[2] = r[2].replace("||19", "|0.500|19"); r[3] = r[3].replace("||0", "|0.900|0")')"
expect "$OBJ" ShownRows '["1|11|DENNY HAMLIN|WINNER|95", "2|78|MARTIN TRUEX JR.|+0.010|2", "3|18|KYLE BUSCH|+0.500|19", "4|4|KEVIN HARVICK|+0.900|0"]'
expect "$OBJ" ShownNote ""
sleep "$DELAY"

step "7/8 A long winner's name (test text): trimmed at a word; the stat line uses the last name"
send "$(edit 'r[0] = "1|11|Alexander Christopher Worthington||95"')"
expect "$OBJ" ShownStat "WORTHINGTON LED 95 OF 200 LAPS · 20 LEAD CHANGES"
sleep "$DELAY"

step "8/8 The finish again, CLEAR then TAKE"
send "$(state)"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" ShownRows "$TOP4"

step "Editor log since the test started"
log_since 'LogCCPhotoFinish|LogCCGraphics: .*CCPhotoFinish' | sed 's/^/  /'
expect_log LogCCPhotoFinish 'UpdatePhotoFinish received while data is delayed' "update held while delayed"
expect_log LogCCPhotoFinish 'Margin "0.000" is not a number of seconds above 0' "a tie refused"
expect_log LogCCPhotoFinish 'second place'"'"'s gap "0.010" is not the margin "0.01" as sent' "margin written differently refused"
expect_log LogCCPhotoFinish 'Margin "abc" is not a number' "bad margin refused"
expect_log LogCCPhotoFinish 'gaps can'"'"'t decrease down the order' "smaller gap below refused"
expect_log LogCCPhotoFinish 'the winner has no gap' "winner with a gap refused"
expect_log LogCCPhotoFinish 'laps led add up to 316, more than the race'"'"'s 200' "too many laps led refused"
expect_log LogCCPhotoFinish '5 rows; 2-4 needed' "five rows refused"
expect_log LogCCPhotoFinish 'car number "18" is not 1-3 digits or is repeated' "repeated car refused"
expect_log LogCCPhotoFinish 'UpdatePhotoFinish refused: Credit is empty' "no credit refused"
expect_log LogCCPhotoFinish 'Driver "Alexander Christopher Worthington" is 33 characters; trimmed to' "long name trimmed"

finish
