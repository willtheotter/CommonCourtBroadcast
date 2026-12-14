#!/usr/bin/env bash
# Transform(View) on the four charts that have two views of the same data: shot chart (Shots <-> Zones), pass chart
# (Grid <-> Depth), spray chart (Balls <-> Totals), leader tower (Rows -> Finish: its top rows fly into the photo
# finish card). For each: the second view's numbers add up to the first's, a frame mid-transform and the frame at
# the end pass the frame check (text size, letters, overlaps, title safe, no empty plate), the read-backs land on
# the view, it goes back, and an unknown view is refused. Ends PASS or FAILED. Talks to 127.0.0.1:30010 only.
#
#   scripts/test_transform.sh
#
# Unreal must be open and in front, level Main loaded, every graphic placed.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
ALL=(CCShotChart CCPassChart CCSprayChart CCLeaderTower CCPhotoFinish CCTicker)
for c in "${ALL[@]}"; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
view() { check_call "$(o "$1")" Transform "$(json 'dict(View=a[0])' "$2")"; }
clear_all() {
  for c in "${ALL[@]}"; do rc_call "$(o "$c")" TakeOut '{}' >/dev/null; done
  sleep 1.3
}
reset_views() {
  rc_call "$(o CCShotChart)" Transform '{"View": "Shots"}' >/dev/null
  rc_call "$(o CCPassChart)" Transform '{"View": "Grid"}' >/dev/null
  rc_call "$(o CCSprayChart)" Transform '{"View": "Balls"}' >/dev/null
  rc_call "$(o CCLeaderTower)" Transform '{"View": "Rows"}' >/dev/null
}
# morph <class> <to> <back> <name> <others on air...>: mid-way and end frames checked, then back.
morph() {
  local c="$1" to="$2" back="$3" name="$4"; shift 4
  view "$c" "$to"
  sleep 0.7
  CC_ANY_FRAME=1 bash "$HERE/check_frame.sh" "transform-$name-mid" "$c" "$@" || bad "$name: mid-transform frame"
  sleep 1.6
  expect "$(o "$c")" CurrentView "$to"
  expect "$(o "$c")" ViewAmount "1"
  bash "$HERE/check_frame.sh" "transform-$name" "$c" "$@" || bad "$name: frame in the $to view"
  view "$c" "$back"
  sleep 2
  expect "$(o "$c")" ViewAmount "0"
}
trap 'reset_views; clear_all' EXIT
# Start from an empty frame: a graphic left on air by an earlier script (a score bug) would fail every check here.
bash "$HERE/clear_all.sh" transform-start >/dev/null || { echo "clear_all.sh failed; not starting." >&2; exit 1; }
clear_all
reset_views

step "1/5 Shot chart, Kobe's 81 (the full game): Shots -> Zones -> Shots"
up CCShotChart UpdateShotChart "$(py replay_shotchart.py --payload-period 4)"
up CCTicker UpdateCrawl "$(py on_this_day.py 06-19)"   # any crawl: the ticker under a transforming chart
check_call "$(o CCShotChart)" TakeIn '{}'
check_call "$(o CCTicker)" TakeIn '{}'
sleep 1.6
ZONES="$(read_prop "$(o CCShotChart)" ShownZones)"
FG="$(read_prop "$(o CCShotChart)" ShownFG)"
echo "  zones: $ZONES   FG $FG"
python3 -I -c '
import json,sys
z=json.loads(sys.argv[1]); m=sum(int(s.split()[-1].split("/")[0]) for s in z); a=sum(int(s.split()[-1].split("/")[1]) for s in z)
sys.exit(0 if f"{m}-{a}"==sys.argv[2] else 1)' "$ZONES" "$FG" && ok "the areas add up to FG $FG" || bad "the areas don't add up to FG $FG"
morph CCShotChart Zones Shots kobe CCTicker
clear_all

step "2/5 Pass chart, Mahomes at the Coliseum: Grid -> Depth -> Grid"
up CCPassChart UpdatePassChart "$(py rams_chiefs.py pass --qb mahomes --final)"
check_call "$(o CCPassChart)" TakeIn '{}'
sleep 1.6
view CCPassChart Depth
sleep 2.4
DEPTH="$(read_prop "$(o CCPassChart)" ShownDepth)"
PZ="$(read_prop "$(o CCPassChart)" ShownZones)"
echo "  depth: $DEPTH"
python3 -I -c '
import json,sys
d=json.loads(sys.argv[1]); z=json.loads(sys.argv[2])
dc=sum(int(r.split("|")[1].split("/")[0]) for r in d); da=sum(int(r.split("|")[1].split("/")[1]) for r in d)
zc=sum(int(r.split("|")[2].split("/")[0]) for r in z); za=sum(int(r.split("|")[2].split("/")[1]) for r in z)
dy=sum(int(r.split("|")[2]) for r in d); zy=sum(int(r.split("|")[3]) for r in z)
sys.exit(0 if (dc,da,dy)==(zc,za,zy) else 1)' "$DEPTH" "$PZ" && ok "SHORT + MEDIUM + DEEP = the 12 zones" || bad "the bands don't add up to the zones"
view CCPassChart Grid
sleep 2
morph CCPassChart Depth Grid rams
clear_all

step "3/5 Spray chart, World Series Game 1 (both teams): Balls -> Totals -> Balls"
up CCSprayChart UpdateSprayChart "$(py ws_g1.py spray --team both)"
check_call "$(o CCSprayChart)" TakeIn '{}'
sleep 1.6
TT="$(read_prop "$(o CCSprayChart)" ShownTypeTotals)"
echo "  totals: $TT"
morph CCSprayChart Totals Balls ws
clear_all

step "4/5 Leader tower -> photo finish, Daytona 500 (official finish, page 1)"
up CCLeaderTower UpdateLeaderTower "$(py daytona16.py tower --final)"
up CCPhotoFinish UpdatePhotoFinish "$(py daytona16.py finish)"
check_call "$(o CCLeaderTower)" TakeIn '{}'
sleep 1.6
view CCLeaderTower Finish
sleep 1.3
CC_ANY_FRAME=1 bash "$HERE/check_frame.sh" transform-daytona-mid any || bad "daytona: mid-flight frame"
sleep 2.5
expect "$(o CCLeaderTower)" CurrentView "Flown"
expect "$(o CCLeaderTower)" bOnAir "False"
expect "$(o CCPhotoFinish)" bOnAir "True"
bash "$HERE/check_frame.sh" transform-daytona CCPhotoFinish || bad "daytona: the card after the flight"
clear_all
reset_views

step "5/5 Refusals: unknown views; Finish with the tower off air"
log_mark
view CCShotChart Grid
view CCPassChart Zones
view CCSprayChart Depth
view CCLeaderTower Finish
sleep 0.3
expect "$(o CCShotChart)" CurrentView "Shots"
expect "$(o CCPassChart)" CurrentView "Grid"
expect "$(o CCSprayChart)" CurrentView "Balls"
expect "$(o CCLeaderTower)" CurrentView "Rows"
expect_log "LogCC" "Transform refused: unknown view 'Grid' (Shots, Zones)" "shot chart refuses Grid"
expect_log "LogCC" "Transform refused: unknown view 'Zones' (Grid, Depth)" "pass chart refuses Zones"
expect_log "LogCC" "Transform refused: unknown view 'Depth' (Balls, Totals)" "spray chart refuses Depth"
expect_log "LogCC" "Transform refused: Finish needs the tower on air showing its rows." "tower refuses Finish off air"

finish
