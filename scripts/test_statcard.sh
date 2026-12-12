#!/usr/bin/env bash
# Cycles the C++ stat card through 10 states, DELAY seconds apart, via Remote Control
# (127.0.0.1 only), reading values back after each and checking the editor log. Ends PASS or FAILED.
# Teams and numbers are made-up test data (the same HAWKS / COMETS as the other tests).
#
#   scripts/test_statcard.sh
#   DELAY=5 scripts/test_statcard.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Stat Card placed (docs/STATCARD.md).
set -euo pipefail
. "$(cd "$(dirname "$0")" && pwd)/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCStatCard)" || exit 1
echo "Stat card: $OBJ"

# up TITLE AWAY AWAYSUB AWAYCOLOR HOME HOMESUB HOMECOLOR STAT...
up() { check_call "$OBJ" UpdateStatCard "$(json 'dict(zip(["Title","AwayLabel","AwaySub","AwayColor","HomeLabel","HomeSub","HomeColor"], a[:7]), Stats=a[7:])' "$@")"; }
trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true; rc_call "$OBJ" TakeIn "{}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/10 CLEAR, PREVIEW off air (HAWKS at COMETS, 4 stats), then TAKE: card, title, headers, then rows one by one"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
up "FIRST HALF" HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "FG %|48.9|44.2" "3PT|7-15|5-18" "REB|22|19" "TO|6|9"
expect "$OBJ" ShownStats '["FG %|48.9|44.2", "3PT|7-15|5-18", "REB|22|19", "TO|6|9"]'
expect "$OBJ" ShownAwayStripe "#C8102E"
expect "$OBJ" ShownHomeStripe "#1D428A"
check_call "$OBJ" TakeIn '{}'
sleep 1.5
expect "$OBJ" bOnAir True
sleep "$DELAY"

step "2/10 Two values change (HAWKS REB 22 -> 24, COMETS TO 9 -> 10): amber underline under each for ~0.8 s"
up "FIRST HALF" HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "FG %|48.9|44.2" "3PT|7-15|5-18" "REB|24|19" "TO|6|10"
expect "$OBJ" LastChangedRows '["REB", "TO"]'
sleep "$DELAY"

step "3/10 Long away name (31 chars -> 22) and long stat label (20 -> 16), both with warnings"
up "FIRST HALF" "NORTHERN TERRITORY THUNDERBIRDS" "12-4" "#C8102E" COMETS "9-7" "#1D428A" "FG %|48.9|44.2" "3PT|7-15|5-18" "REB|24|19" "SECOND CHANCE POINTS|11|4"
expect "$OBJ" ShownAwayLabel "NORTHERN TERRITORY THU"
expect "$OBJ" ShownStats '["FG %|48.9|44.2", "3PT|7-15|5-18", "REB|24|19", "SECOND CHANCE PO|11|4"]'
sleep "$DELAY"

step "4/10 Colours: away #1A1F2B (too dark, warns, kept), home 'blue' (not hex, warns, neutral grey)"
up "FIRST HALF" HAWKS "12-4" "#1A1F2B" COMETS "9-7" "blue" "FG %|48.9|44.2" "3PT|7-15|5-18" "REB|24|19" "TO|6|10"
expect "$OBJ" ShownAwayStripe "#1A1F2B"
expect "$OBJ" ShownHomeStripe "#5A6472"
sleep "$DELAY"

step "5/10 Eight rows sent: one malformed, one with an 8-char value, one too many -> 5 rows shown"
up "THIRD QUARTER" HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "PTS|58|51" "FG %|47.1|43.8" "3PT|9-21|7-24" "BLK|3" "REB|31|27" "FT|12345678|4" "AST|14|11" "TO|8|12"
expect "$OBJ" ShownStats '["PTS|58|51", "FG %|47.1|43.8", "3PT|9-21|7-24", "REB|31|27", "AST|14|11"]'
sleep "$DELAY"

step "6/10 Empty title is refused: THIRD QUARTER stays"
up "  " HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "PTS|1|1" "REB|1|1" "AST|1|1"
expect "$OBJ" ShownTitle "THIRD QUARTER"
sleep "$DELAY"

step "7/10 Player card: TOP SCORERS, NO. 23 (HAWKS) vs NO. 7 (COMETS), 3 rows; card gets shorter"
up "TOP SCORERS" "NO. 23" HAWKS "#C8102E" "NO. 7" COMETS "#1D428A" "PTS|31|27" "REB|8|11" "AST|6|4"
expect "$OBJ" ShownStats '["PTS|31|27", "REB|8|11", "AST|6|4"]'
expect "$OBJ" ShownHomeSub COMETS
sleep "$DELAY"

step "8/10 DATA DELAYED: caption in the title bar, values dimmed; PTS 31 -> 33 sent now must NOT show"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
up "TOP SCORERS" "NO. 23" HAWKS "#C8102E" "NO. 7" COMETS "#1D428A" "PTS|33|27" "REB|8|11" "AST|6|4"
expect "$OBJ" bDataDelayed True
expect "$OBJ" StatsValue '["PTS|33|27", "REB|8|11", "AST|6|4"]'
expect "$OBJ" ShownStats '["PTS|31|27", "REB|8|11", "AST|6|4"]'
sleep "$DELAY"

step "9/10 Data restored: PTS 33 appears, underlined"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
expect "$OBJ" ShownStats '["PTS|33|27", "REB|8|11", "AST|6|4"]'
expect "$OBJ" LastChangedRows '["PTS"]'
sleep "$DELAY"

step "10/10 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1.5
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1.5
expect "$OBJ" bOnAir True

step "Editor log since the test started"
log_since 'LogCCStatCard|LogCCGraphics: .*CCStatCard' | sed 's/^/  /'
expect_log LogCCStatCard 'AwayLabel "NORTHERN TERRITORY THUNDERBIRDS" is 31 characters; trimmed to "NORTHERN TERRITORY THU"' "name trim warning"
expect_log LogCCStatCard 'Stat label "SECOND CHANCE POINTS" is 20 characters; trimmed to "SECOND CHANCE PO"' "label trim warning"
expect_log LogCCStatCard 'AwayColor "#1A1F2B": stripe contrast' "dark stripe warning"
expect_log LogCCStatCard 'HomeColor "blue" is not a hex colour' "invalid colour warning"
expect_log LogCCStatCard 'Stat 4 "BLK|3" is not LABEL|away|home' "malformed row dropped"
expect_log LogCCStatCard 'Stat 6 "FT|12345678|4": a value is longer than 7 characters' "long value row dropped"
expect_log LogCCStatCard '1 more stat row(s) sent than fit; only the first 5 are shown.' "extra row dropped"
expect_log LogCCStatCard 'UpdateStatCard refused: Title is empty' "empty title refused"
expect_log LogCCStatCard 'UpdateStatCard received while data is delayed' "update held while delayed"

finish
