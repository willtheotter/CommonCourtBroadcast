#!/usr/bin/env bash
# Steps the QB duel card through 11 states via Remote Control (127.0.0.1 only), reading values back after each
# and checking the editor log. Ends PASS or FAILED.
# Lines come from data/classics/rams_chiefs_2018.json through scripts/rams_chiefs.py (Rams 54, Chiefs 51,
# nflverse play-by-play, CC BY 4.0); the final lines are the ground truth. Lines marked "test text" are
# made-up edits of those states, to hit a limit or a refusal (the long name is Mahomes' full name).
#
#   scripts/test_qbduel.sh
#   DELAY=5 scripts/test_qbduel.sh    # slower
#
# Unreal must be open with level Main loaded and a CC QB Duel placed (docs/QBDUEL.md).
# TAKE puts it in the card slot, so it takes the stat card, shot chart or pass chart out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCQBDuel)" || exit 1
echo "QB duel: $OBJ"

CREDIT="Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0"
state() { python3 -I "$HERE/rams_chiefs.py" duel "$@"; }
send() { check_call "$OBJ" UpdateQBDuel "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); $code; print(json.dumps(s))"; }
lines() { expect "$OBJ" ShownAwayLine "$1"; expect "$OBJ" ShownHomeLine "$2"; }
changed() { expect "$OBJ" ShownChanged "$(json 'a' "$@")"; }

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/11 CLEAR, kickoff (both 0/0), TAKE: names, KC and LAR, credit, REPLAY tag; nothing underlined"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state --upto 1:15:00)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Card
expect "$OBJ" bInTitleSafe True
echo "  canvas rect: $(read_prop "$OBJ" CanvasRect); $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownAwayPasser "Patrick Mahomes"
expect "$OBJ" ShownHomePasser "Jared Goff"
expect "$OBJ" ShownTeams "KC|LAR"
expect "$OBJ" ShownCredit "$CREDIT"
lines "0/0|0|0|0" "0/0|0|0|0"
changed
sleep "$DELAY"

step "2/11 Q1 12:06, Goff to Woods TD: Goff 4/4, 50, 1 TD; his three changed values underlined"
send "$(state --upto 1:12:06)"
lines "0/0|0|0|0" "4/4|50|1|0"
changed "home CMP/ATT" "home YDS" "home TD"
expect "$OBJ" UnderlinesVisible 3
sleep 1

step "3/11 Underlines go after 3 s"
sleep 3
expect "$OBJ" UnderlinesVisible 0
sleep "$DELAY"

step "4/11 Q3 11:01, Goff's own TD run: Mahomes 18/21, 251, 3 TD; Goff 18/28, 211, 2 TD, +1 RUSH TD"
send "$(state --upto 3:11:01)"
lines "18/21|251|3|0" "18/28|211|2|0"
expect "$OBJ" ShownHomeNote "+1 RUSH TD"
expect "$OBJ" ShownAwayNote ""
changed "away CMP/ATT" "away YDS" "away TD" "home CMP/ATT" "home YDS" "home TD"
expect "$OBJ" UnderlinesVisible 6
sleep "$DELAY"

step "5/11 DATA DELAYED, then the final arrives: the Q3 lines must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(state --final)"
expect "$OBJ" bDataDelayed True
lines "18/21|251|3|0" "18/28|211|2|0"
sleep "$DELAY"

step "6/11 Data restored: the ground truth, Mahomes 33/46, 478, 6, 3; Goff 31/49, 413, 4, 0, +1 RUSH TD"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
lines "33/46|478|6|3" "31/49|413|4|0"
expect "$OBJ" ShownHomeNote "+1 RUSH TD"
changed "away CMP/ATT" "away YDS" "away TD" "away INT" "home CMP/ATT" "home YDS" "home TD"
sleep "$DELAY"

step "7/11 The same update again: nothing changed, nothing underlined"
send "$(state --final)"
changed
expect "$OBJ" UnderlinesVisible 0
sleep "$DELAY"

step "8/11 Sides swapped (test text): a new matchup is not a change, so nothing is underlined"
send "$(edit 'a = {k[4:]: v for k, v in s.items() if k.startswith("Away")}; h = {k[4:]: v for k, v in s.items() if k.startswith("Home")}; s.update({"Away" + k: v for k, v in h.items()}); s.update({"Home" + k: v for k, v in a.items()})' --final)"
expect "$OBJ" ShownAwayPasser "Jared Goff"
lines "31/49|413|4|0" "33/46|478|6|3"
changed
sleep "$DELAY"

step "9/11 Refused (test text): 47 of 46, '33/46', no credit, no home passer, TD -1"
send "$(edit 's["AwayCmpAtt"] = "47-46"' --final)"
send "$(edit 's["HomeCmpAtt"] = "31/49"' --final)"
send "$(edit 's["Credit"] = ""' --final)"
send "$(edit 's["HomePasser"] = " "' --final)"
send "$(edit 's["AwayTD"] = -1' --final)"
expect "$OBJ" ShownAwayPasser "Jared Goff"
lines "31/49|413|4|0" "33/46|478|6|3"
sleep "$DELAY"

step "10/11 Long name (Mahomes' full name, 24 characters): trimmed to 22 with a warning, fits its half"
send "$(edit 's["AwayPasser"] = "Patrick Lavon Mahomes II"' --final)"
expect "$OBJ" ShownAwayPasser "Patrick Lavon Mahomes"
lines "33/46|478|6|3" "31/49|413|4|0"
expect "$OBJ" bInTitleSafe True
send "$(state --final)"
sleep "$DELAY"

step "11/11 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
lines "33/46|478|6|3" "31/49|413|4|0"

step "Editor log since the test started"
log_since 'LogCCQBDuel|LogCCGraphics: .*CCQBDuel' | sed 's/^/  /'
expect_log LogCCQBDuel 'UpdateQBDuel received while data is delayed' "update held while delayed"
expect_log LogCCQBDuel 'UpdateQBDuel refused: CmpAtt "47-46" is not completions-attempts' "47 of 46 refused"
expect_log LogCCQBDuel 'UpdateQBDuel refused: CmpAtt "31/49" is not completions-attempts' "bad format refused"
expect_log LogCCQBDuel 'UpdateQBDuel refused: Credit is empty' "no credit refused"
expect_log LogCCQBDuel 'UpdateQBDuel refused: HomePasser is empty' "no passer refused"
expect_log LogCCQBDuel 'UpdateQBDuel refused: a TD or INT count is negative' "negative TD refused"
expect_log LogCCQBDuel 'AwayPasser "Patrick Lavon Mahomes II" is 24 characters; trimmed to "Patrick Lavon Mahomes"' "long name trimmed"

finish
