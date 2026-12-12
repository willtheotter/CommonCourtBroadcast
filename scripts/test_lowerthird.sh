#!/usr/bin/env bash
# Cycles the C++ lower third through 9 states, DELAY seconds apart, via Remote Control
# (127.0.0.1 only), reading values back after each and checking the editor log. Ends PASS or FAILED.
#
#   scripts/test_lowerthird.sh
#   DELAY=5 scripts/test_lowerthird.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Lower Third placed (docs/LOWERTHIRD.md).
set -euo pipefail
. "$(cd "$(dirname "$0")" && pwd)/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCLowerThird)" || exit 1
echo "Lower third: $OBJ"

up() { check_call "$OBJ" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "$@")"; }
num() { read_prop "$OBJ" "$1" 2>/dev/null || echo 0; }
# Never leave it stuck on DATA DELAYED or off air if the script is interrupted.
trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true; rc_call "$OBJ" TakeIn "{}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/9 CLEAR, then PREVIEW off air: load 'HAWKS AT COMETS' while hidden, then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
up "HAWKS AT COMETS" "Tip-off from the Arena" "" ""
expect "$OBJ" ShownHeadline "HAWKS AT COMETS"
sleep 1
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
sleep "$DELAY"

step "2/9 LIVE tag + score headline + subtitle (palette amber)"
up "HAWKS 42 - COMETS 39" "Second quarter, 4:32 remaining" "LIVE" ""
expect "$OBJ" ShownTag LIVE
expect "$OBJ" ShownAccent "#F2B705"
w2="$(num CurrentPlateWidth)"
echo "  plate width: $w2 px"
sleep "$DELAY"

step "3/9 One line, no tag: 'HALFTIME' (plate shrinks, sits on the same bottom edge)"
up "HALFTIME" "" "" ""
expect "$OBJ" ShownSubtitle ""
w3="$(num CurrentPlateWidth)"
echo "  plate width: $w3 px"
if python3 -I -c 'import sys; sys.exit(0 if float(sys.argv[1]) < float(sys.argv[2]) else 1)' "$w3" "$w2"; then ok "plate narrower ($w3 < $w2)"; else bad "plate did not shrink ($w3 vs $w2)"; fi
sleep "$DELAY"

step "4/9 Long headline (45 chars): trimmed to 32 with a warning; custom accent #4FC3F7"
up "NORTHERN TERRITORY THUNDERBIRDS ON A 12-0 RUN" "Third quarter" "RUN" "#4FC3F7"
expect "$OBJ" ShownHeadline "NORTHERN TERRITORY THUNDERBIRDS"
expect "$OBJ" ShownAccent "#4FC3F7"
w4="$(num CurrentPlateWidth)"
echo "  plate width: $w4 px (box is 1100)"
if python3 -I -c 'import sys; sys.exit(0 if float(sys.argv[1]) <= 1100.01 else 1)' "$w4"; then ok "plate stays inside the 1100 px box"; else bad "plate is $w4 px, wider than the box"; fi
sleep "$DELAY"

step "5/9 Unreadable accent #777777 (tag contrast < 4.5:1): falls back to amber, warning logged"
up "COMETS TIMEOUT" "Third quarter, 6:10 remaining" "TIMEOUT" "#777777"
expect "$OBJ" ShownAccent "#F2B705"
sleep "$DELAY"

step "6/9 Empty headline is refused: COMETS TIMEOUT stays"
up "   " "Should not appear" "" ""
expect "$OBJ" ShownHeadline "COMETS TIMEOUT"
expect "$OBJ" ShownSubtitle "Third quarter, 6:10 remaining"
sleep "$DELAY"

step "7/9 DATA DELAYED: caption appears; an update sent now (HAWKS 58 - COMETS 51) must NOT show"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
up "HAWKS 58 - COMETS 51" "End of third quarter" "FINAL 3Q" ""
expect "$OBJ" bDataDelayed True
expect "$OBJ" HeadlineValue "HAWKS 58 - COMETS 51"
expect "$OBJ" ShownHeadline "COMETS TIMEOUT"
sleep "$DELAY"

step "8/9 Data restored: the held update appears"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
expect "$OBJ" ShownHeadline "HAWKS 58 - COMETS 51"
expect "$OBJ" ShownTag "FINAL 3Q"
sleep "$DELAY"

step "9/9 CLEAR then TAKE (watch the staged bar -> plate -> text)"
check_call "$OBJ" TakeOut '{}'
sleep 1.5
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1.5
expect "$OBJ" bOnAir True

step "Editor log since the test started"
log_since 'LogCCLowerThird|LogCCGraphics: .*CCLowerThird' | sed 's/^/  /'
expect_log LogCCLowerThird 'Headline "NORTHERN TERRITORY THUNDERBIRDS ON A 12-0 RUN" is 45 characters; trimmed to "NORTHERN TERRITORY THUNDERBIRDS"' "trim warning"
expect_log LogCCLowerThird 'AccentColor "#777777": tag text contrast' "contrast fallback warning"
expect_log LogCCLowerThird 'UpdateLowerThird refused: Headline is empty' "empty headline refused"
expect_log LogCCLowerThird 'UpdateLowerThird received while data is delayed' "update held while delayed"

finish
