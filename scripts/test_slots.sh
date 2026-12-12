#!/usr/bin/env bash
# Checks the screen slots across every placed graphic, via Remote Control (127.0.0.1 only):
# one graphic per slot (TAKE takes the other one out, and logs it), no two on-air graphics overlapping,
# every graphic inside title safe, and each one where the docs place it. Ends PASS or FAILED.
#
#   scripts/test_slots.sh
#
# A graphic that isn't placed is reported and skipped. The refusal of an overlapping TAKE needs an actor
# moved onto another, so it's a manual check: docs/GRAPHICS.md#slots.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1

# class, slot, expected canvas rect "x,y,w,h" (docs placements; the shot chart includes its REPLAY tag)
GRAPHICS=(
  "CCScoreBug|bug|96,54,800,186"
  "CCLowerThird|lower-third|96,800,1100,140"
  "CCStatCard|card|1184,220,640,500"
  "CCShotChart|card|1224,86,600,804"
  "CCTicker|ticker|96,966,1728,56"
  "CCFootballBug|bug|96,54,760,110"
  "CCBaseballBug|bug|96,54,760,110"
  "CCSprayChart|card|1224,86,600,804"
  "CCPitchSequence|card|1184,156,640,564"
  "CCLeaderTower|tower|96,256,400,530"
  "CCPhotoFinish|card|1184,156,640,564"
  "CCPassChart|card|1224,86,600,804"
  "CCQBDuel|card|1184,156,640,564"
)
# obj CLASS: the placed actor's path, or nothing (bash 3.2 on macOS: no associative arrays)
obj() { local v="OBJ_$1"; echo "${!v:-}"; }
PLACED=()
for g in "${GRAPHICS[@]}"; do
  cls="${g%%|*}"
  if found="$( { [ "$cls" = CCScoreBug ] && find_actor CCScoreBug_1; } 2>/dev/null || find_actor "$cls" 2>/dev/null)"; then
    printf -v "OBJ_$cls" '%s' "$found"
    PLACED+=("$cls")
  else
    echo "  SKIP: no $cls placed in level Main (docs give its placement)"
  fi
done
log_mark

step "1/5 CLEAR everything"
for cls in "${PLACED[@]}"; do check_call "$(obj $cls)" TakeOut '{}'; done
sleep 1.2
for cls in "${PLACED[@]}"; do expect "$(obj $cls)" bOnAir False; done

step "2/5 Where each graphic sits (canvas px) and title safe (96 / 54)"
for g in "${GRAPHICS[@]}"; do
  IFS='|' read -r cls slot rect <<<"$g"
  [ -n "$(obj $cls)" ] || continue
  expect "$(obj $cls)" Slot "$(python3 -I -c 'import sys; print({"bug":"Bug","lower-third":"Lower Third","card":"Card","ticker":"Ticker","tower":"Tower"}[sys.argv[1]])' "$slot")"
  expect "$(obj $cls)" CanvasRect "$rect"
  expect "$(obj $cls)" bInTitleSafe True
done

CARD="$(obj CCStatCard)"; CHART="$(obj CCShotChart)"
if [ -n "$CARD" ] && [ -n "$CHART" ]; then
  step "3/5 Card slot: TAKE stat card, then TAKE shot chart -> the stat card goes out by itself"
  check_call "$CARD" TakeIn '{}'
  expect "$CARD" LastTakeIn "on air"
  sleep 1
  check_call "$CHART" TakeIn '{}'
  sleep 1.2
  expect "$CARD" bOnAir False
  expect "$CHART" bOnAir True
  expect "$CHART" LastTakeIn "on air (took ${CARD##*.} out of slot card)"
  step "   ...and back: TAKE stat card -> the shot chart goes out"
  check_call "$CARD" TakeIn '{}'
  sleep 1.2
  expect "$CHART" bOnAir False
  expect "$CARD" bOnAir True
else
  step "3/5 Card slot: needs both the stat card and the shot chart placed (skipped)"
fi

BUG="$(obj CCScoreBug)"; FBUG="$(obj CCFootballBug)"; BBUG="$(obj CCBaseballBug)"
if [ -n "$BUG" ] && [ -n "$FBUG" ]; then
  step "   Bug slot: TAKE score bug, then TAKE football bug -> the score bug goes out by itself"
  check_call "$BUG" TakeIn '{}'
  sleep 1
  check_call "$FBUG" TakeIn '{}'
  sleep 1.2
  expect "$BUG" bOnAir False
  expect "$FBUG" bOnAir True
  expect "$FBUG" LastTakeIn "on air (took ${BUG##*.} out of slot bug)"
  if [ -n "$BBUG" ]; then
    step "   ...TAKE baseball bug -> the football bug goes out by itself"
    check_call "$BBUG" TakeIn '{}'
    sleep 1.2
    expect "$FBUG" bOnAir False
    expect "$BBUG" bOnAir True
    expect "$BBUG" LastTakeIn "on air (took ${FBUG##*.} out of slot bug)"
    check_call "$BBUG" TakeOut '{}'
  else
    check_call "$FBUG" TakeOut '{}'
  fi
  sleep 1.2
else
  step "   Bug slot: needs both the score bug and the football bug placed (skipped)"
fi

step "4/5 One graphic in every slot on air together: none refused, none overlapping"
for cls in CCScoreBug CCLowerThird CCStatCard CCTicker CCLeaderTower; do
  [ -n "$(obj $cls)" ] || continue
  check_call "$(obj $cls)" TakeIn '{}'
done
sleep 1.2
rects=()
for cls in CCScoreBug CCLowerThird CCStatCard CCTicker CCLeaderTower; do
  [ -n "$(obj $cls)" ] || continue
  expect "$(obj $cls)" bOnAir True
  expect "$(obj $cls)" LastTakeIn "on air"
  rects+=("$cls=$(read_prop "$(obj $cls)" CanvasRect)")
done
if out="$(python3 -I -c '
import sys, itertools
r = {}
for a in sys.argv[1:]:
    k, v = a.split("=", 1); x, y, w, h = map(float, v.split(",")); r[k] = (x, y, x + w, y + h)
bad = [f"{a} and {b}" for a, b in itertools.combinations(r, 2)
       if r[a][0] < r[b][2] and r[b][0] < r[a][2] and r[a][1] < r[b][3] and r[b][1] < r[a][3]]
print("; ".join(bad) or f"{len(r)} on air, no overlaps")
sys.exit(1 if bad else 0)' "${rects[@]}")"; then ok "$out"; else bad "overlapping: $out"; fi

step "5/5 CLEAR everything"
for cls in "${PLACED[@]}"; do check_call "$(obj $cls)" TakeOut '{}'; done
sleep 1.2
for cls in "${PLACED[@]}"; do expect "$(obj $cls)" bOnAir False; done

step "Editor log since the test started"
log_since 'LogCCGraphics: .*(takes|refused|title safe)' | sed 's/^/  /'
if [ -n "$CARD" ] && [ -n "$CHART" ]; then
  expect_log LogCCGraphics "${CHART##*.}: TakeIn takes ${CARD##*.} out of slot card" "chart takes the stat card out"
  expect_log LogCCGraphics "${CARD##*.}: TakeIn takes ${CHART##*.} out of slot card" "stat card takes the chart out"
fi
if [ -n "$BUG" ] && [ -n "$FBUG" ]; then
  expect_log LogCCGraphics "${FBUG##*.}: TakeIn takes ${BUG##*.} out of slot bug" "football bug takes the score bug out"
  [ -z "$BBUG" ] || expect_log LogCCGraphics "${BBUG##*.}: TakeIn takes ${FBUG##*.} out of slot bug" "baseball bug takes the football bug out"
fi
if log_since 'LogCCGraphics: .*TakeIn refused' | grep -q .; then bad "a TakeIn was refused (see the log above)"; else ok "no TakeIn refused"; fi
if log_since 'LogCCGraphics: .*outside title safe' | grep -q .; then bad "a graphic is outside title safe"; else ok "nothing outside title safe"; fi

finish
