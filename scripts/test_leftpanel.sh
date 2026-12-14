#!/usr/bin/env bash
# The left panel with each Classic's real data (scripts/left_panel.py), four graphics on air at once: bug (top
# left), card or chart (right), ticker (bottom) and the panel (left, above the ticker), then the same frame with a
# lower third too (the panel ends at y 786, the lower third starts at 800). Every frame passes the frame check:
# expected graphics only, no overlaps, all inside title safe, nothing too small, no empty plate. Then the panel's
# slot (shared with the leader tower) and its refusals. Ends PASS or FAILED. Talks to 127.0.0.1:30010 only.
#
#   scripts/test_leftpanel.sh
#
# Unreal must be open and in front, level Main loaded, every graphic placed (scripts/place_actors.py).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
ALL=(CCScoreBug CCFootballBug CCBaseballBug CCLowerThird CCStatCard CCShotChart CCQBDuel CCPassChart
     CCPitchSequence CCSprayChart CCLeaderTower CCTicker CCLeftPanel)
for c in "${ALL[@]}"; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
clear_all() { bash "$HERE/clear_all.sh" leftpanel-clear >/dev/null || bad "CLEAR"; }
# four <name> <bug> <card>: the four on air, checked; then a lower third as well, checked.
four() {   # four <name> <bug> <card> [CCTicker]: the ticker only where that date has an ON THIS DAY crawl
  local name="$1" bug="$2" card="$3" tick=("${@:4}")
  for c in "$bug" "$card" ${tick[@]+"${tick[@]}"} CCLeftPanel; do check_call "$(o "$c")" TakeIn '{}'; done
  sleep 1.6
  bash "$HERE/check_frame.sh" "panel-$name" "$bug" "$card" ${tick[@]+"${tick[@]}"} CCLeftPanel || bad "$name: on air"
  check_call "$(o CCLowerThird)" TakeIn '{}'
  sleep 1.2
  bash "$HERE/check_frame.sh" "panel-$name-lt" "$bug" "$card" ${tick[@]+"${tick[@]}"} CCLeftPanel CCLowerThird || bad "$name: with a lower third"
  clear_all
}
trap clear_all EXIT
clear_all
py left_panel.py check >/dev/null && ok "left_panel.py check: every final state adds up" || bad "left_panel.py check"

step "1/8 Game 7: key moments (all four in), score bug, stat card, ticker"
up CCScoreBug UpdateScoreBug "$(py g7.py bug --moment 9)"
up CCStatCard UpdateStatCard "$(py g7.py card)"
up CCTicker UpdateCrawl "$(py on_this_day.py 06-19)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py g7 --moment final)"
up CCLowerThird UpdateLowerThird '{"Headline": "THE SHOT", "Subtitle": "KYRIE IRVING THREE OVER STEPHEN CURRY", "Tag": "REPLAY", "AccentColor": ""}'
four g7 CCScoreBug CCStatCard
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py g7 --moment "THE BLOCK")"
expect "$(o CCLeftPanel)" ShownRows "$(python3 -I -c 'import json; print(json.dumps(["THE BLOCK|89-89|1:50 \u00b7 JAMES ON IGUODALA"]))')"

step "2/8 Kobe's 81: points by quarter (81), shot chart (no sports crawl on Jan. 22, 2006)"
up CCScoreBug UpdateScoreBug "$(py g7.py bug --moment 9)"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py kobe --period 4)"
for c in CCShotChart CCLeftPanel; do check_call "$(o "$c")" TakeIn '{}'; done
sleep 1.6
bash "$HERE/check_frame.sh" panel-kobe CCShotChart CCLeftPanel || bad "kobe: panel, chart"
clear_all

step "3/8 Rams-Chiefs: touchdowns, football bug, QB duel, ticker"
up CCFootballBug UpdateFootballBug "$(py rams_chiefs.py bug --final)"
up CCQBDuel UpdateQBDuel "$(py rams_chiefs.py duel --final)"
up CCTicker UpdateCrawl "$(py on_this_day.py 11-19)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py rams)"
four rams CCFootballBug CCQBDuel CCTicker

step "4/8 Super Bowl LI: the comeback, football bug, pass chart, ticker"
up CCFootballBug UpdateFootballBug "$(py sb51.py bug --final)"
up CCPassChart UpdatePassChart "$(py sb51.py pass --final)"
up CCTicker UpdateCrawl "$(py on_this_day.py 02-05)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py sb51)"
four sb51 CCFootballBug CCPassChart CCTicker

step "5/8 World Series Game 1: line score, baseball bug, spray chart, ticker"
up CCBaseballBug UpdateBaseballBug "$(py ws_g1.py bug --final)"
up CCSprayChart UpdateSprayChart "$(py ws_g1.py spray --team both)"
up CCTicker UpdateCrawl "$(py on_this_day.py 10-25)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ws)"
four ws CCBaseballBug CCSprayChart CCTicker

step "6/8 Ohtani: two-way by inning, baseball bug, pitch card (no sports crawl on Oct. 17, 2025)"
up CCBaseballBug UpdateBaseballBug "$(py nlcs_g4.py bug --final)"
up CCPitchSequence UpdatePitchSequence "$(py ws_g1.py pitches --at "Freddie Freeman" --inning 10)"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ohtani)"
four ohtani CCBaseballBug CCPitchSequence

step "7/8 One left slot: the panel takes the leader tower out (and the tower the panel)"
up CCLeaderTower UpdateLeaderTower "$(py daytona16.py tower --final)"
expect "$(o CCLeftPanel)" Slot "Tower"
check_call "$(o CCLeaderTower)" TakeIn '{}'; sleep 1
check_call "$(o CCLeftPanel)" TakeIn '{}'; sleep 1
expect "$(o CCLeaderTower)" bOnAir "False"
expect "$(o CCLeftPanel)" bOnAir "True"
check_call "$(o CCLeaderTower)" TakeIn '{}'; sleep 1
expect "$(o CCLeftPanel)" bOnAir "False"
clear_all

step "8/8 Refusals keep the current panel"
log_mark
BEFORE="$(read_prop "$(o CCLeftPanel)" ShownTitle)"
up CCLeftPanel UpdateLeftPanel '{"Kicker": "", "Title": "", "Rows": ["A|1||"], "Latest": 0, "Tag": "", "Credit": "x"}'
up CCLeftPanel UpdateLeftPanel '{"Kicker": "", "Title": "T", "Rows": ["A|1||"], "Latest": 0, "Tag": "", "Credit": ""}'
up CCLeftPanel UpdateLeftPanel '{"Kicker": "", "Title": "T", "Rows": ["|1||"], "Latest": 0, "Tag": "", "Credit": "c"}'
up CCLeftPanel UpdateLeftPanel '{"Kicker": "", "Title": "T", "Rows": ["A|1||1.5"], "Latest": 0, "Tag": "", "Credit": "c"}'
up CCLeftPanel UpdateLeftPanel '{"Kicker": "", "Title": "T", "Rows": ["A|1||"], "Latest": 2, "Tag": "", "Credit": "c"}'
up CCLeftPanel UpdateLeftPanel "$(python3 -I -c 'import json; print(json.dumps({"Kicker": "", "Title": "T", "Rows": ["R%d|1||" % i for i in range(8)], "Latest": 0, "Tag": "", "Credit": " ".join(["word"] * 50)}))')"
sleep 0.3
expect "$(o CCLeftPanel)" ShownTitle "$BEFORE"
expect_log "LogCCLeftPanel" "UpdateLeftPanel refused: Title is empty" "empty title"
expect_log "LogCCLeftPanel" "UpdateLeftPanel refused: Credit is empty" "empty credit"
expect_log "LogCCLeftPanel" "row 1 has no label" "row without a label"
expect_log "LogCCLeftPanel" "row 1 bar '1.5' isn't a number 0-1" "bar out of range"
expect_log "LogCCLeftPanel" "Latest 2 is outside 0..1" "latest out of range"
expect_log "LogCCLeftPanel" "credits are never cut" "credit too long for four lines"

finish
