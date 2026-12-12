#!/usr/bin/env bash
# First dry-runs the whole Kobe replay (replay_shotchart.py --dry-run). Then cycles the C++ shot chart through 11 states built from Kobe's 81 (the common-court timeline, read in
# place by replay_shotchart.py), DELAY seconds apart, via Remote Control (127.0.0.1 only). Reads values
# back after each and checks the editor log. Ends PASS or FAILED.
#
#   scripts/test_shotchart.sh
#   DELAY=5 scripts/test_shotchart.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Shot Chart placed (docs/SHOTCHART.md).
# The stat card shares the card slot: TAKE on the shot chart takes it out (checked in step 1).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

# Before anything goes on air: every event of the timeline through the payload builder and the replay's
# printout, with the chart's own shot rules and the running points checked (no Unreal needed).
echo "Dry run of the whole replay (no Unreal):"
if ! dry="$(python3 -I "$HERE/replay_shotchart.py" --dry-run 2>&1)"; then
  printf '%s\n' "$dry" | tail -15 | sed 's/^/  /'
  echo "FAILED: the replay dry run; nothing was sent to Unreal."
  exit 1
fi
printf '%s\n' "$dry" | tail -2 | sed 's/^/  /'

rc_up || exit 1
OBJ="$(find_actor CCShotChart)" || exit 1
echo "Shot chart: $OBJ"

payload() { python3 -I "$HERE/replay_shotchart.py" "$@"; }
# edit <python expression over d (the payload dict)> <payload json>: prints the edited payload.
edit() { python3 -I -c "import json,sys; d=json.loads(sys.argv[2]); $1; print(json.dumps(d))" "$1" "$2"; }
field() { python3 -I -c 'import json,sys; v=json.loads(sys.argv[1])[sys.argv[2]]; print(len(v) if isinstance(v,list) else v)' "$1" "$2"; }
# send <payload json>: UpdateShotChart, reported in one short line (the shot list is long).
send() {
  local out what; out="$(rc_call "$OBJ" UpdateShotChart "$1" 2>&1)" || true
  what="UpdateShotChart ($(field "$1" Player), $(field "$1" Shots) shots, FG $(field "$1" FG))"
  if grep -q '^HTTP 200$' <<<"$out"; then ok "$what"; else bad "$what"; sed 's/^/    /' <<<"$out"; fi
}

P5="$(payload --payload-fga 5)" || exit 1   # fails here if the timeline can't be read
trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true; rc_call "$OBJ" TakeIn "{}" >/dev/null 2>&1 || true' EXIT
log_mark

# The stat card shares the card slot: put it on air, and step 1's TAKE must take it out by itself.
CARD="$(find_actor CCStatCard 2>/dev/null)" || CARD=""
if [ -n "$CARD" ]; then
  step "0/11 Stat card on air (same slot as the shot chart)"
  check_call "$CARD" TakeIn '{}'
  expect "$CARD" bOnAir True
fi

step "1/11 CLEAR, PREVIEW off air (first 5 attempts), then TAKE: card, court swings up, markers pop"
check_call "$OBJ" TakeOut '{}'
sleep 1.2
expect "$OBJ" bOnAir False
send "$P5"
expect "$OBJ" ShownShotCount 5
expect "$OBJ" ShownFG "$(field "$P5" FG)"
check_call "$OBJ" TakeIn '{}'
sleep 1.5
expect "$OBJ" bOnAir True
if [ -n "$CARD" ]; then
  expect "$CARD" bOnAir False
  expect "$OBJ" LastTakeIn "on air (took ${CARD##*.} out of slot card)"
fi
sleep "$DELAY"

step "2/11 6th attempt arrives: it pops in with an expanding ring"
P6="$(payload --payload-fga 6)"
send "$P6"
expect "$OBJ" ShownShotCount 6
expect "$OBJ" LastPopSeq "$(field "$P6" Latest)"
sleep "$DELAY"

step "3/11 Halftime: 18 attempts, FG 10-18, 3PT 1-2, FT 5-6 (26 points)"
HALF="$(payload --payload-period 2)"
send "$HALF"
expect "$OBJ" ShownShotCount 18
expect "$OBJ" ShownFG 10-18
expect "$OBJ" ShownThreePT 1-2
expect "$OBJ" ShownFT 5-6
sleep "$DELAY"

step "4/11 Long player name (36 chars, test text): trimmed to 24 with a warning"
send "$(edit 'd["Player"]="THIS NAME IS LONGER THAN TWENTY FOUR"' "$HALF")"
expect "$OBJ" ShownPlayer "THIS NAME IS LONGER THAN"
sleep "$DELAY"

step "5/11 Two bad shots added (off court, not a shot): dropped with warnings, chart unchanged"
send "$(edit 'd["Shots"] += ["99|10|1|2|9999", "abc"]' "$HALF")"
expect "$OBJ" ShownShotCount 18
expect "$OBJ" ShownPlayer "Kobe Bryant"
sleep "$DELAY"

step "6/11 FG counter that doesn't match the plotted shots (12-18): refused"
send "$(edit 'd["FG"]="12-18"' "$HALF")"
expect "$OBJ" ShownFG 10-18
sleep "$DELAY"

step "7/11 Empty player: refused"
send "$(edit 'd["Player"]="  "' "$HALF")"
expect "$OBJ" ShownPlayer "Kobe Bryant"
sleep "$DELAY"

step "8/11 DATA DELAYED: kicker and top edge turn amber; end of Q3 sent now must NOT show"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(payload --payload-period 3)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" FGValue 21-33
expect "$OBJ" ShownFG 10-18
sleep "$DELAY"

step "9/11 Data restored: end of Q3 appears (FG 21-33), newest shot pops"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
expect "$OBJ" ShownShotCount 33
expect "$OBJ" ShownFG 21-33
sleep "$DELAY"

step "10/11 Final: 46 attempts, FG 28-46, 3PT 7-13, FT 18-20 (the box score); 8/9 at the rim"
FINAL="$(payload --payload-period 4)"
send "$FINAL"
expect "$OBJ" ShownShotCount 46
expect "$OBJ" ShownFG 28-46
expect "$OBJ" ShownThreePT 7-13
expect "$OBJ" ShownFT 18-20
stacks="$(read_prop "$OBJ" ShownStacks)"
echo "  stacks: $stacks"
if grep -qF '"25,0:8/9"' <<<"$stacks"; then ok "rim stack 25,0:8/9"; else bad "rim stack 25,0:8/9 not in $stacks"; fi
expect "$OBJ" LastPopSeq "$(field "$FINAL" Latest)"
sleep "$DELAY"

step "11/11 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1.5
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1.5
expect "$OBJ" bOnAir True

step "Editor log since the test started"
log_since 'LogCCShotChart|LogCCGraphics: .*CCShotChart' | sed 's/^/  /'
expect_log LogCCShotChart 'Player "THIS NAME IS LONGER THAN TWENTY FOUR" is 36 characters; trimmed to "THIS NAME IS LONGER THAN"' "name trim warning"
expect_log LogCCShotChart 'Shot 19 "99|10|1|2|9999" is off the half court' "off-court shot dropped"
expect_log LogCCShotChart 'Shot 20 "abc" is not x|y|made|value|seq' "malformed shot dropped"
expect_log LogCCShotChart 'UpdateShotChart refused: FG 12-18 doesn'"'"'t match the 18 shot(s) plotted (10 made)' "mismatched counter refused"
expect_log LogCCShotChart 'UpdateShotChart refused: Player is empty' "empty player refused"
expect_log LogCCShotChart 'UpdateShotChart received while data is delayed' "update held while delayed"
if [ -n "$CARD" ]; then
  expect_log LogCCGraphics "${OBJ##*.}: TakeIn takes ${CARD##*.} out of slot card" "slot: stat card taken out"
fi

finish
