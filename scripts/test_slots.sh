#!/usr/bin/env bash
# Checks the screen slots across every placed graphic, via Remote Control (127.0.0.1 only):
# one graphic per slot (TAKE takes the other one out, and logs it), no two on-air graphics overlapping,
# every graphic inside title safe, and each one where the docs place it; then a full page: bug, card, ticker and
# the left panel on air together (and a lower third with them), frame-checked. Ends PASS or FAILED.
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
  "CCLowerThird|lower-third|96,740,1100,120"
  "CCStatCard|card|1184,220,640,500"
  "CCShotChart|card|1224,56,600,804"
  "CCTicker|ticker|96,966,1728,56"
  "CCFootballBug|bug|96,54,760,110"
  "CCBaseballBug|bug|96,54,760,110"
  "CCSprayChart|card|1224,56,600,804"
  "CCPitchSequence|card|1184,156,640,564"
  "CCLeaderTower|left|96,256,400,476"
  "CCLeftPanel|left|96,256,400,shown"   # as tall as its rows (ShownHeight, 476 at most); the top stays on 256
  "CCSlate|slate|96,54,1728,972"
  "CCPhotoFinish|card|1184,156,640,564"
  "CCPassChart|card|1224,56,600,804"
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

step "2/5 Where each graphic sits (canvas px), title safe (96 / 54), facing the camera (Rotation Z -90)"
for g in "${GRAPHICS[@]}"; do
  IFS='|' read -r cls slot rect <<<"$g"
  [ -n "$(obj $cls)" ] || continue
  expect "$(obj $cls)" Slot "$(python3 -I -c 'import sys; print({"bug":"Bug","lower-third":"Lower Third","card":"Card","ticker":"Ticker","left":"Tower","slate":"Slate"}[sys.argv[1]])' "$slot")"
  [ "${rect##*,}" != shown ] || rect="${rect%,*},$(printf '%.0f' "$(read_prop "$(obj $cls)" ShownHeight)")"
  expect "$(obj $cls)" CanvasRect "$rect"
  expect "$(obj $cls)" bInTitleSafe True
  expect "$(obj $cls)" bFacesCamera True
done

# rotate CLASS...: TAKE each placed one in turn; each must take the one before it out of the slot by itself
rotate() {
  local slot="$1"; shift
  local prev="" cls o
  for cls in "$@"; do
    o="$(obj $cls)"; [ -n "$o" ] || continue
    check_call "$o" TakeIn '{}'
    sleep 1.2
    expect "$o" bOnAir True
    if [ -n "$prev" ]; then
      expect "$(obj $prev)" bOnAir False
      expect "$o" LastTakeIn "on air (took $(obj $prev | sed 's/.*\.//') out of slot $slot)"
    else
      expect "$o" LastTakeIn "on air"
    fi
    prev="$cls"
  done
  [ -z "$prev" ] || { check_call "$(obj $prev)" TakeOut '{}'; sleep 1.2; expect "$(obj $prev)" bOnAir False; }
}

step "3/5 Card slot: each card in turn takes the one before it out (stat card, shot chart, pass chart, QB duel, spray chart, pitch card, photo finish, stat card)"
rotate card CCStatCard CCShotChart CCPassChart CCQBDuel CCSprayChart CCPitchSequence CCPhotoFinish CCStatCard
step "   Bug slot: score bug, football bug, baseball bug, score bug: each takes the one before it out"
rotate bug CCScoreBug CCFootballBug CCBaseballBug CCScoreBug
step "   Left slot: leader tower, left panel, leader tower: each takes the one before it out"
rotate left CCLeaderTower CCLeftPanel CCLeaderTower

step "4/5 A full page: bug, card, ticker, left panel and a lower third on air together: none refused, none overlapping"
check_call "$(obj CCLeftPanel)" UpdateLeftPanel "$(python3 -I "$HERE/left_panel.py" g7 --moment final)"
for cls in CCScoreBug CCLowerThird CCStatCard CCTicker CCLeftPanel; do
  [ -n "$(obj $cls)" ] || continue
  check_call "$(obj $cls)" TakeIn '{}'
done
sleep 1.2
rects=()
for cls in CCScoreBug CCLowerThird CCStatCard CCTicker CCLeftPanel; do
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
# The rendered frame: all five drawn, inside title safe, no overlaps, nothing too small, no empty plate.
bash "$HERE/check_frame.sh" slots-page CCScoreBug CCLowerThird CCStatCard CCTicker CCLeftPanel || bad "the full page frame"
check_call "$(obj CCLowerThird)" TakeOut '{}'
sleep 1.2
bash "$HERE/check_frame.sh" slots-four CCScoreBug CCStatCard CCTicker CCLeftPanel || bad "the four-graphic frame"

step "5/5 CLEAR everything"
for cls in "${PLACED[@]}"; do check_call "$(obj $cls)" TakeOut '{}'; done
sleep 1.2
for cls in "${PLACED[@]}"; do expect "$(obj $cls)" bOnAir False; done

step "Editor log since the test started"
log_since 'LogCCGraphics: .*(takes|refused|title safe)' | sed 's/^/  /'
# every handover of the rotations above is in the log
log_takes() {
  local slot="$1"; shift; local prev="" cls
  for cls in "$@"; do
    [ -n "$(obj $cls)" ] || continue
    [ -z "$prev" ] || expect_log LogCCGraphics "$(obj $cls | sed 's/.*\.//'): TakeIn takes $(obj $prev | sed 's/.*\.//') out of slot $slot" "$cls takes $prev out"
    prev="$cls"
  done
}
log_takes card CCStatCard CCShotChart CCPassChart CCQBDuel CCSprayChart CCPitchSequence CCPhotoFinish CCStatCard
log_takes bug CCScoreBug CCFootballBug CCBaseballBug CCScoreBug
log_takes left CCLeaderTower CCLeftPanel CCLeaderTower
if log_since 'LogCCGraphics: .*TakeIn refused' | grep -q .; then bad "a TakeIn was refused (see the log above)"; else ok "no TakeIn refused"; fi
if log_since 'LogCCGraphics: .*outside title safe' | grep -q .; then bad "a graphic is outside title safe"; else ok "nothing outside title safe"; fi

finish
