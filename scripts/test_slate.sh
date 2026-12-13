#!/usr/bin/env bash
# Steps the CC Slate through every Classic's title card and the credits card via Remote Control (127.0.0.1 only),
# reading values back, checking each frame (letters, text size, title safe) and the refusals. Ends PASS or FAILED.
#
#   scripts/test_slate.sh
#
# Unreal must be open and in front, level Main loaded, the CC Slate placed (docs/GRAPHICS.md, Slate).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
SLATE="$(find_actor CCSlate)" || exit 1
BUG="$(find_actor CCScoreBug)" || exit 1
echo "Slate: $SLATE"
cleanup() { rc_call "$SLATE" TakeOut '{}' >/dev/null 2>&1 || true; rc_call "$SLATE" SetDataDelayed '{"bDelayed": false}' >/dev/null 2>&1 || true; }
trap cleanup EXIT
bash "$HERE/clear_all.sh" slate-clear >/dev/null || bad "CLEAR before the test"
log_mark

step "1/5 Placement: slate slot, the whole title-safe area, facing the camera"
expect "$SLATE" Slot Slate
expect "$SLATE" CanvasRect "96,54,1728,972"
expect "$SLATE" bInTitleSafe True
expect "$SLATE" bFacesCamera True

step "2/5 Each Classic's title card: CLASSIC · event · date · venue, REPLAY tag; frame checked"
for c in g7 kobe rams sb51 ws nlcs daytona; do
  p="$(python3 -I "$HERE/slates.py" open "$c")"
  line="$(python3 -I -c 'import json,sys; s=json.loads(sys.argv[1]); print(" · ".join(x for x in (s["Kicker"], s["Title"], s["Subtitle"]) if x))' "$p")"
  check_call "$SLATE" UpdateSlate "$p"
  expect "$SLATE" ShownLine "$line"
  expect "$SLATE" ShownTag REPLAY
  check_call "$SLATE" TakeIn '{}'
  sleep 1.2
  bash "$HERE/check_frame.sh" "slate-$c" CCSlate || bad "slate $c frame"
  check_call "$SLATE" TakeOut '{}'
  sleep 0.8
done

step "3/5 The credits card: every credit line in full, frame checked"
check_call "$SLATE" UpdateSlate "$(python3 -I "$HERE/slates.py" credits)"
expect "$SLATE" ShownTitle "DATA CREDITS"
n="$(python3 -I -c 'import json,sys; print(len(json.loads(sys.argv[1])["Lines"]))' "$(python3 -I "$HERE/slates.py" credits)")"
got="$(read_prop "$SLATE" ShownLines | python3 -I -c 'import json,sys; print(len(json.load(sys.stdin)))' 2>/dev/null || echo "?")"
[ "$got" = "$n" ] && ok "ShownLines has all $n credit lines" || bad "ShownLines has $got lines, expected $n"
check_call "$SLATE" TakeIn '{}'
sleep 1.2
bash "$HERE/check_frame.sh" slate-credits CCSlate || bad "credits frame"

step "4/5 It covers the frame: TakeIn is refused while another graphic is on air"
check_call "$SLATE" TakeOut '{}'
sleep 0.8
check_call "$BUG" TakeIn '{}'
sleep 1
check_call "$SLATE" TakeIn '{}'
expect "$SLATE" bOnAir False
check_call "$BUG" TakeOut '{}'
sleep 1

step "5/5 Refusals keep the current slate: empty title, 13 lines, an empty line, a credit line too long to show in full"
check_call "$SLATE" UpdateSlate '{"Kicker":"","Title":"  ","Subtitle":"","Lines":[],"Tag":""}'
check_call "$SLATE" UpdateSlate "$(python3 -I -c 'import json; print(json.dumps({"Kicker":"","Title":"X","Subtitle":"","Lines":["a"]*13,"Tag":""}))')"
check_call "$SLATE" UpdateSlate '{"Kicker":"","Title":"X","Subtitle":"","Lines":["a"," "],"Tag":""}'
check_call "$SLATE" UpdateSlate "$(python3 -I -c 'import json; print(json.dumps({"Kicker":"","Title":"X","Subtitle":"","Lines":["c"*201],"Tag":""}))')"
expect "$SLATE" ShownTitle "DATA CREDITS"
sleep 1
expect_log LogCCSlate "UpdateSlate refused: Title is empty" "empty title refused"
expect_log LogCCSlate "UpdateSlate refused: 13 lines; at most 12" "13 lines refused"
expect_log LogCCSlate "UpdateSlate refused: line 2 is empty" "empty line refused"
expect_log LogCCSlate "credits are never cut" "a credit too long refused, not cut"
expect_log LogCCGraphics "TakeIn refused: it would overlap CCScoreBug_1" "TakeIn over the bug refused"

finish
