#!/usr/bin/env bash
# Every graphic on air with real data from each Classic, then the same frames with DATA DELAYED on: the frame check
# (scripts/check_frame.sh) fails any on-air string below the minimum size (18 px; credit and source lines 15 px,
# at 1920x1080), any string too small to judge, and anything else it checks (letters, overlaps, title safe).
# Ends PASS or FAILED. Talks to 127.0.0.1:30010 only.
#
#   scripts/test_textsize.sh
#
# Unreal must be open and in front, level Main loaded, every graphic placed.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
ALL=(CCScoreBug CCFootballBug CCBaseballBug CCLowerThird CCStatCard CCShotChart CCQBDuel CCPassChart CCPitchSequence
     CCSprayChart CCLeaderTower CCPhotoFinish CCTicker)
# Object paths, one variable per class (bash 3.2: no associative arrays).
for c in "${ALL[@]}"; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
clear_all() { for c in "${ALL[@]}"; do rc_call "$(o "$c")" SetDataDelayed '{"bDelayed": false}' >/dev/null; rc_call "$(o "$c")" TakeOut '{}' >/dev/null; done; sleep 1.3; }
# frame <name> <classes...>: takes them in, checks the frame, then again with DATA DELAYED on all of them.
frame() {
  local name="$1"; shift
  for c in "$@"; do check_call "$(o "$c")" TakeIn '{}'; done
  sleep 1.6
  bash "$HERE/check_frame.sh" "size-$name" "$@" || bad "$name: text size / frame"
  for c in "$@"; do check_call "$(o "$c")" SetDataDelayed '{"bDelayed": true}'; done
  sleep 0.8
  bash "$HERE/check_frame.sh" "size-$name-delayed" "$@" || bad "$name with DATA DELAYED: text size / frame"
  clear_all
}
trap clear_all EXIT
clear_all

step "1/8 Game 7: score bug (final), stat card, ticker"
up CCScoreBug UpdateScoreBug "$(py g7.py bug --moment 9)"
up CCStatCard UpdateStatCard "$(py g7.py card)"
up CCTicker UpdateCrawl "$(py on_this_day.py 06-19)"
frame g7 CCScoreBug CCStatCard CCTicker

step "2/8 Kobe's 81: shot chart (the full game), ticker"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
up CCTicker UpdateCrawl "$(py on_this_day.py 01-22)"
frame kobe CCShotChart CCTicker

step "3/8 Rams-Chiefs: football bug (final), pass chart (Mahomes), ticker"
up CCFootballBug UpdateFootballBug "$(py rams_chiefs.py bug --final)"
up CCPassChart UpdatePassChart "$(py rams_chiefs.py pass --qb mahomes --final)"
up CCTicker UpdateCrawl "$(py on_this_day.py 11-19)"
frame rams CCFootballBug CCPassChart CCTicker

step "4/8 Super Bowl LI: football bug (final), QB duel, lower third (opener)"
up CCFootballBug UpdateFootballBug "$(py sb51.py bug --final)"
up CCQBDuel UpdateQBDuel "$(py sb51.py duel --final)"
up CCLowerThird UpdateLowerThird "$(py sb51.py lower --opener)"
frame sb51 CCFootballBug CCQBDuel CCLowerThird

step "5/8 World Series Game 1: baseball bug (final), pitch card (Freeman, 10th), ticker"
up CCBaseballBug UpdateBaseballBug "$(py ws_g1.py bug --final)"
up CCPitchSequence UpdatePitchSequence "$(py ws_g1.py pitches --at "Freddie Freeman" --inning 10)"
up CCTicker UpdateCrawl "$(py on_this_day.py 10-25)"
frame ws CCBaseballBug CCPitchSequence CCTicker

step "6/8 Ohtani: baseball bug (final), spray chart, lower third"
up CCBaseballBug UpdateBaseballBug "$(py nlcs_g4.py bug --final)"
up CCSprayChart UpdateSprayChart "$(py nlcs_g4.py spray)"
up CCLowerThird UpdateLowerThird "$(py nlcs_g4.py lower --exit)"
frame ohtani CCBaseballBug CCSprayChart CCLowerThird

step "7/8 World Series Game 1: spray chart, both teams (the most balls in play)"
up CCSprayChart UpdateSprayChart "$(py ws_g1.py spray --team both)"
frame ws-spray CCSprayChart

step "8/8 Daytona 500: leader tower (official finish), photo finish card, ticker"
up CCLeaderTower UpdateLeaderTower "$(py daytona16.py tower --final)"
up CCPhotoFinish UpdatePhotoFinish "$(py daytona16.py finish)"
up CCTicker UpdateCrawl "$(py on_this_day.py 02-21)"
frame daytona CCLeaderTower CCPhotoFinish CCTicker

finish
