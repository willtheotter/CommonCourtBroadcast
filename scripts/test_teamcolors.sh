#!/usr/bin/env bash
# Team colours (data/team_colors.json, from each team's Wikipedia article): every team's bar and ink against the
# contrast floors, then a full page per Classic in its teams' colours (bug stripes, the card or chart and the left
# panel in the featured team's accent, a lower third in the scoring team's colour), each frame-checked: text
# legible (ink contrast), nothing too small, no overlaps, title safe. Then the refusals (a colour under the floor,
# the known dark navy among them, changes nothing) and CLEAR back to the palette accent. Ends PASS or FAILED.
# Talks to 127.0.0.1:30010 only.
#
#   scripts/test_teamcolors.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
ALL=(CCScoreBug CCFootballBug CCBaseballBug CCLowerThird CCStatCard CCShotChart CCQBDuel CCPassChart
     CCPitchSequence CCSprayChart CCTicker CCLeftPanel)
for c in "${ALL[@]}"; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
accent() { up "$1" SetTeamAccent "$(py team_colors.py accent "$2")"; expect "$(o "$1")" ShownTeamAccent "$(py team_colors.py accent "$2" | python3 -I -c 'import json,sys; d=json.load(sys.stdin); print(d["Bar"] + "|" + d["Ink"])')"; }
clear_all() { bash "$HERE/clear_all.sh" teamcolors-clear >/dev/null || bad "CLEAR"; }
page() {
  local name="$1"; shift
  for c in "$@"; do check_call "$(o "$c")" TakeIn '{}'; done
  sleep 1.6
  bash "$HERE/check_frame.sh" "team-$name" "$@" || bad "$name: the page in team colours"
  clear_all
}
trap clear_all EXIT
clear_all

step "1/7 The data: each team's colours as its article lists them, bar >= 3:1 and ink >= 4.5:1 against the panel"
if out="$(py team_colors.py check)"; then ok "team_colors.py check: $(echo "$out" | tail -1)"; else echo "$out"; bad "team_colors.py check"; fi

step "2/7 Game 7: CLE and GSW stripes on the score bug, Cleveland's accent on the stat card and the panel, a Cleveland lower third"
up CCScoreBug UpdateScoreBug "$(py g7.py bug --moment 9)"
up CCScoreBug SetTeamColors '{"AwayColor": "'"$(py team_colors.py bar CLE)"'", "HomeColor": "'"$(py team_colors.py bar GSW)"'"}'
expect "$(o CCScoreBug)" ShownTeamColors "$(py team_colors.py bar CLE)|$(py team_colors.py bar GSW)"
up CCStatCard UpdateStatCard "$(py g7.py card)"
accent CCStatCard CLE; accent CCLeftPanel CLE
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py g7 --moment final)"
up CCLowerThird UpdateLowerThird "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import g7; print(json.dumps(g7.lower("THE BLOCK", "LeBron James on Andre Iguodala")))' "$HERE")"
expect "$(o CCLowerThird)" ShownAccent "$(py team_colors.py bar CLE)"
up CCTicker UpdateCrawl "$(py on_this_day.py 06-19)"
page g7 CCScoreBug CCStatCard CCLeftPanel CCLowerThird CCTicker

step "3/7 Kobe's 81: TOR and LAL stripes, the Lakers' accent on the shot chart (made shots, kicker) and the panel"
up CCScoreBug UpdateScoreBug "$(py left_panel.py kobe --bug --final)"
up CCScoreBug SetTeamColors "$(py team_colors.py stripes TOR LAL)"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
accent CCShotChart LAL; accent CCLeftPanel LAL
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py kobe --period 4)"
page kobe CCScoreBug CCShotChart CCLeftPanel CCTicker

step "4/7 Rams-Chiefs: KC and LAR stripes and possession marker on the football bug, Mahomes' pass chart in Kansas City's accent"
up CCFootballBug UpdateFootballBug "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import rams_chiefs as r; t = r.load(); print(json.dumps(r.bug_state(t, len(t["plays"]) - 1)))' "$HERE")"
up CCPassChart UpdatePassChart "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import rams_chiefs as r; t = r.load(); print(json.dumps(r.pass_state(t, "mahomes")))' "$HERE")"
accent CCPassChart KC; accent CCLeftPanel LAR
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py rams)"
page rams CCFootballBug CCPassChart CCLeftPanel CCTicker

step "5/7 World Series Game 1: NYY and LAD stripes on the baseball bug, the Dodgers' accent on the spray chart and the panel"
up CCBaseballBug UpdateBaseballBug "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.bug_after(t, len(t["plays"]) - 1)))' "$HERE")"
up CCSprayChart UpdateSprayChart "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.spray_state(t, upto=len(t["plays"]) - 1)))' "$HERE")"
accent CCSprayChart LAD; accent CCLeftPanel LAD
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ws)"
page ws CCBaseballBug CCSprayChart CCLeftPanel CCTicker

step "6/7 Refusals: the known dark navy and an ink under 4.5:1 are refused; the accent on air doesn't change"
accent CCStatCard NYY
log_mark
check_call "$(o CCStatCard)" SetTeamAccent '{"Bar": "#132448", "Ink": "#FFFFFF"}'
check_call "$(o CCStatCard)" SetTeamAccent '{"Bar": "#55617B", "Ink": "#55617B"}'
check_call "$(o CCStatCard)" SetTeamAccent '{"Bar": "navy", "Ink": "#FFFFFF"}'
check_call "$(o CCScoreBug)" SetTeamColors '{"AwayColor": "#002244", "HomeColor": "#41609D"}'
sleep 1.5   # the editor writes its log a moment later
expect_log LogCCGraphics "SetTeamAccent refused: bar #132448 is" "the Yankees' listed navy as a bar"
expect_log LogCCGraphics "SetTeamAccent refused: ink #55617B is" "an ink under 4.5:1"
expect_log LogCCGraphics "aren't both hex colours" "a colour name"
expect_log LogCCGraphics "SetTeamColors refused: #002244 is" "New England's listed navy as a stripe"
expect "$(o CCStatCard)" ShownTeamAccent "$(py team_colors.py bar NYY)|$(python3 -I -c 'import json,sys; print(json.load(open(sys.argv[1]))["teams"]["NYY"]["ink"])' "$HERE/../data/team_colors.json")"

step "7/7 CLEAR: every graphic back to the palette accent, the score bug's stripes neutral"
clear_all
for c in "${ALL[@]}"; do expect "$(o "$c")" ShownTeamAccent ""; done
expect "$(o CCScoreBug)" ShownTeamColors ""

finish
