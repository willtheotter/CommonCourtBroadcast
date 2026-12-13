#!/usr/bin/env bash
# The demo videos' segments, one per Classic, shared by demo.sh and demo_<sport>.sh. Source it; don't run it.
#
#   run_demo g7 kobe            # CLEAR, Game 7, CLEAR, Kobe's 81, CLEAR
#
# Segments: g7 kobe rams brady ws ohtani daytona. Each one:
#   - opens on a full-frame title slate, about 3 s: CLASSIC · <event> · <date> · <venue>, REPLAY tag, all from the
#     data files (scripts/slates.py); Game 7, Super Bowl LI and the NLCS then have their replay's own opener lower
#     third with its data credit;
#   - crawls that Classic's ON THIS DAY news on the ticker (data/on_this_day.json, Wikipedia, CC BY-SA 4.0);
#   - plays its replay at 3x with --camera: slow push-ins on the key moments, which hold 11 s (Kobe's 81: the
#     camera orbits the court on the final line);
#   - ends on a frame check of its final state (scripts/check_frame.sh), held 6 s.
# After the last segment, an end slate lists every data credit in full, and the background photo credits.
# Backgrounds: each slate first puts up that Classic's photo (blurred, darkened, drifting; its credit bottom right,
# and as a line on the slate); CLEAR fades it to black. BACKGROUND=0 runs on plain black (no photo credits).
# run_demo dry-runs every replay it will use first, then CLEARs (scripts/clear_all.sh: everything off air,
# DATA DELAYED off, camera to Program, empty-frame check) at the start, between segments and at the end. Any
# failure stops the run. Every cue prints the elapsed time; frames go to Saved/CCChecks/demo-<name>.png.
#
# Unreal must be open with level Main, all fourteen graphics (the slate too) and the CC Camera Rig placed. Keep the editor in
# front (the crawl and the camera follow the frame rate). Talks to 127.0.0.1:30010 only.
set -euo pipefail
HERE="${HERE:-$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)}"
. "$HERE/rc_lib.sh"

REPLAY_SPEED=3   # replays at 3x (scripts/pacing.py: cards stay on 8 s or more, lower thirds 9 s)
HOLD=11          # seconds on each key moment
END_HOLD=10      # seconds on each segment's final state
BREATHE=2        # seconds of empty frame after each CLEAR, before the next title card
VIEW_HOLD=9      # seconds a chart holds a view before and after it transforms
# Background photos behind the graphics (venue or city, data/backgrounds.json): on by default; BACKGROUND=0 runs
# on plain black, for overlays and keying.
BACKGROUND="${BACKGROUND:-1}"
PHOTOS=(); [ "$BACKGROUND" = 0 ] || PHOTOS=(--photos)

# call <object> <function> <json>: stops the demo if anything is refused.
call() {
  local out; out="$(rc_call "$1" "$2" "$3" 2>&1)" || true
  grep -q '^HTTP 200$' <<<"$out" || { echo "  $2 on ${1##*.} failed:"; sed 's/^/    /' <<<"$out"; exit 1; }
}
lower()  { call "$LOWER" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "$@")"; }
otd()    { call "$TICK" UpdateCrawl "$(python3 -I "$HERE/on_this_day.py" "$1")"; }
chart()  { call "$CHART" UpdateShotChart "$(python3 -I "$HERE/replay_shotchart.py" "$@")"; }
# kobe <left_panel.py kobe args>: the left panel (points by quarter) and the score bug at that point of Kobe's 81
kobe()   { call "$PANEL" UpdateLeftPanel "$(python3 -I "$HERE/left_panel.py" kobe "$@")"
           call "$BUG" UpdateScoreBug "$(python3 -I "$HERE/left_panel.py" kobe "$@" --bug)"; }
delayed() { call "$1" SetDataDelayed "{\"bDelayed\": $2}"; }
# take <object> In|Out: a refused TakeIn (overlap, facing away) answers HTTP 200, so read what it did.
take() {
  call "$1" "Take$2" '{}'
  if [ "$2" = In ]; then
    local r; r="$(read_prop "$1" LastTakeIn)"
    case "$r" in "on air"*) ;; *) echo "  TakeIn on ${1##*.}: $r (see the editor log); stopping."; exit 1;; esac
  fi
}
# checkpoint <name> <expected on air...|none>: the frame must hold exactly those graphics (scripts/check_frame.sh).
checkpoint() {
  local name="$1"; shift
  sleep 1.2   # a settled frame: TakeIn / TakeOut animations (0.4-1 s) have finished
  "$HERE/check_frame.sh" "demo-$name" "$@" | grep -v "INFO frame" || { echo "  Checkpoint $name failed (Saved/CCChecks/demo-$name.png); stopping."; exit 1; }
}
clear_all() {
  "$HERE/clear_all.sh" "demo-$1" | grep -v "INFO frame" || { echo "  CLEAR failed; stopping."; exit 1; }
}

# Time: T0 is the start of the run, S0 the start of the current segment.
T0=0; S0=0
now() { python3 -I -c 'import time; print(time.monotonic())'; }
elapsed() { python3 -I -c 'import sys,time; d=time.monotonic()-float(sys.argv[1]); print(f"{int(d // 60)}:{d % 60:04.1f}")' "$T0"; }
cue() { printf '%7s  %s\n' "$(elapsed)" "$1"; }
at() {
  python3 -I -c 'import sys,time; d=float(sys.argv[1])-(time.monotonic()-float(sys.argv[2])); time.sleep(max(0.0,d))' "$1" "$S0"
  cue "$2"
}
section() { S0="$(now)"; cue "== $1"; }
# slate <classic>: the full-frame title slate that opens a Classic (scripts/slates.py open <classic>), checked
# (title safe, text size) while it's up, about 3 s in all.
slate() {
  if [ "$BACKGROUND" != 0 ]; then
    local b; b="$(python3 -I "$HERE/backgrounds.py" args "$1")" || { echo "  The $1 background fails its check; stopping."; exit 1; }
    call "$RIG" SetBackground "$b"
    [ -n "$(read_prop "$RIG" ShownBackground)" ] || { echo "  SetBackground was refused (see the editor log); stopping."; exit 1; }
    cue "Background: $(python3 -I "$HERE/backgrounds.py" credit "$1")"
  fi
  local p; p="$(python3 -I "$HERE/slates.py" open "$1" ${PHOTOS[@]+"${PHOTOS[@]}"})"
  cue "Slate: $(python3 -I -c 'import json,sys; s=json.loads(sys.argv[1]); print(" · ".join(x for x in (s["Kicker"], s["Title"], s["Subtitle"]) if x) + " [" + s["Tag"] + "]")' "$p")"
  call "$SLATE" UpdateSlate "$p"
  take "$SLATE" In
  checkpoint "slate-$1" "$SLATE"
  take "$SLATE" Out
  sleep 0.6
}
# end_slate: every data credit, in full, about 11 s.
end_slate() {
  cue "End slate: DATA CREDITS, every credit line in full"
  call "$SLATE" UpdateSlate "$(python3 -I "$HERE/slates.py" credits ${PHOTOS[@]+"${PHOTOS[@]}"})"
  take "$SLATE" In
  checkpoint credits "$SLATE"
  sleep 9
  take "$SLATE" Out
  sleep 0.6
}
# replay <script> <args...>: at REPLAY_SPEED with camera push-ins; prints its ground-truth check and the camera
# cues; a failed check stops the demo.
replay() {
  local script="$1"; shift
  local out rc=0 peaks="$HERE/../Saved/CCChecks/peak-failed.txt"
  rm -f "$peaks"
  out="$(python3 -I "$HERE/$script" --speed "$REPLAY_SPEED" "$@" 2>&1)" || rc=$?
  grep -E "camera:" <<<"$out" | sed 's/^ */        /' || true
  sed -n '/Ground truth/,$p' <<<"$out" | sed 's/^/        /'
  [ "$rc" -eq 0 ] || { echo "  $script failed (exit $rc):"; tail -5 <<<"$out" | sed 's/^/    /'; exit 1; }
  if grep -qE "camera: .*(refused|failed)|no CC Camera Rig" <<<"$out"; then echo "  A camera cue didn't land (above); stopping."; exit 1; fi
  if [ -s "$peaks" ]; then echo "  A push-in's peak frame failed (above, Saved/CCChecks/peak-*.png); stopping."; exit 1; fi
}

# ---------- segments ----------

seg_g7() {
  section "Basketball classic: 2016 NBA Finals Game 7, ${REPLAY_SPEED}x"
  slate g7
  cue "Ticker on: ON THIS DAY · JUNE 19, 2016"
  otd 06-19; take "$TICK" In
  cue "Replay: opener lower third (Wikipedia credit), the bug through the quarters, then the 4th; push-ins and ${HOLD} s on THE BLOCK and THE SHOT; FINAL with the stat card"
  replay replay_g7.py --hold "$HOLD" --camera
  cue "HOLD: FINAL 93-89 and the stat card"
  checkpoint g7 "$BUG" "$CARD" "$TICK" "$PANEL"
  sleep "$END_HOLD"
}

seg_kobe() {
  section "Basketball classic: Kobe Bryant's 81"
  slate kobe
  otd 01-22
  at 7 "Shot chart on: end of the 3rd (FG 21-33), REPLAY; ticker on: ON THIS DAY · JAN. 22, 2006"
  chart --payload-period 3
  kobe --period 3
  call "$CHART" SetTeamAccent "$(python3 -I "$HERE/team_colors.py" accent LAL)"
  call "$PANEL" SetTeamAccent "$(python3 -I "$HERE/team_colors.py" accent LAL)"
  call "$BUG" SetTeamColors "$(python3 -I "$HERE/team_colors.py" stripes TOR LAL)"
  take "$BUG" In; take "$CHART" In; take "$TICK" In; take "$PANEL" In
  local t=16 fga
  for fga in $(seq 34 46); do
    at "$t" "  Kobe shot $fga of 46"
    chart --payload-fga "$fga"
    kobe --fga "$fga"
    t="$(python3 -I -c "print($t + 3)")"
  done
  at 58 "  Final free throws: FG 28-46, 3PT 7-13, FT 18-20 (81 pts); the camera orbits the court"
  chart --payload-period 4
  kobe --period 4
  call "$RIG" CameraMove '{"Preset": "OrbitCourt", "Focus": ""}'
  checkpoint kobe "$BUG" "$CHART" "$TICK" "$PANEL"   # waits for the orbit to end on the program frame
  cue "  DATA DELAYED on the ticker and the shot chart (both hold what they show)"
  delayed "$TICK" true; delayed "$CHART" true
  sleep 5
  cue "  Data restored"
  delayed "$TICK" false; delayed "$CHART" false
  sleep "$VIEW_HOLD"
  cue "  The same 46 shots by area: the markers glide to RIM, PAINT, MID-RANGE, CORNER 3, ABOVE THE BREAK 3"
  call "$CHART" Transform '{"View": "Zones"}'
  checkpoint kobe-zones "$BUG" "$CHART" "$TICK" "$PANEL"
  sleep "$VIEW_HOLD"
}

seg_rams() {
  section "Football classic: Rams 54, Chiefs 51 from Q4 2:55, ${REPLAY_SPEED}x"
  slate rams
  cue "Ticker on: ON THIS DAY · NOV. 19, 2018"
  otd 11-19; take "$TICK" In
  cue "Replay: football bug, QB duel / pass chart, TD lower thirds; push-in and ${HOLD} s on Everett's 40-yd TD"
  replay replay_rams_chiefs.py --jump --hold "$HOLD" --camera
  cue "HOLD: FINAL, the QB duel's final lines"
  checkpoint rams "$FBUG" "$DUEL" "$TICK" "$PANEL"
  sleep "$END_HOLD"
  cue "  Mahomes' pass chart, then the same attempts as SHORT / MEDIUM / DEEP"
  take "$DUEL" Out
  take "$PASS" In
  sleep "$VIEW_HOLD"
  call "$PASS" Transform '{"View": "Depth"}'
  checkpoint rams-depth "$FBUG" "$PASS" "$TICK" "$PANEL"
  sleep "$VIEW_HOLD"
}

seg_brady() {
  section "Football classic: Super Bowl LI (Brady), from the tying drive through overtime, ${REPLAY_SPEED}x"
  slate sb51
  cue "Ticker on: ON THIS DAY · FEB. 5, 2017"
  otd 02-05; take "$TICK" In
  cue "Replay: opener lower third (nflverse credit), football bug, Brady's pass chart / QB line card; push-ins and ${HOLD} s on the tying 2-pt catch and the OT touchdown; FINAL/OT, White's line, 31 STRAIGHT POINTS, FIRST SUPER BOWL DECIDED IN OT"
  replay replay_sb51.py --jump --hold "$HOLD" --camera
  cue "HOLD: FINAL/OT 34-28 and James White's line"
  checkpoint brady "$FBUG" "$CARD" "$TICK" "$PANEL"
  sleep "$END_HOLD"
}

seg_ws() {
  section "Baseball classic: 2024 World Series Game 1, bottom of the 10th, ${REPLAY_SPEED}x"
  slate ws
  cue "Ticker on: ON THIS DAY · OCT. 25, 2024"
  otd 10-25; take "$TICK" In
  cue "Replay: baseball bug, pitch card; push-in and ${HOLD} s on Freeman's slam (FINAL/10), then the spray chart"
  replay replay_ws_g1.py --jump --hold "$HOLD" --camera
  cue "HOLD: the spray chart with the slam outlined, FINAL/10"
  checkpoint ws "$BBUG" "$SPRAY" "$TICK" "$PANEL"
  sleep "$VIEW_HOLD"
  cue "  The same balls in play by hit type: each flies into its column, the counts count up"
  call "$SPRAY" Transform '{"View": "Totals"}'
  checkpoint ws-totals "$BBUG" "$SPRAY" "$TICK" "$PANEL"
  sleep "$VIEW_HOLD"
}

seg_ohtani() {
  section "Baseball classic: Ohtani, 2025 NLCS Game 4, highlights, ${REPLAY_SPEED}x"
  slate nlcs
  cue "Ticker on: ON THIS DAY · OCT. 17, 2025"
  otd 10-17; take "$TICK" In
  cue "Replay: opener lower third (Retrosheet), baseball bug, pitch card, his spray chart; push-ins and ${HOLD} s on each home run, the 10th strikeout and his exit; FINAL, the two-way line, SWEEP 4-0 · NLCS MVP, FIRST PITCHER WITH 3 HR, 10 K"
  replay replay_nlcs_g4.py --highlights --hold "$HOLD" --camera
  cue "HOLD: FINAL 5-1 and his two-way line"
  checkpoint ohtani "$BBUG" "$CARD" "$TICK" "$PANEL"
  sleep "$END_HOLD"
}

seg_daytona() {
  section "Racing classic: 2016 Daytona 500, the last lap, ${REPLAY_SPEED}x"
  slate daytona
  cue "Ticker on: ON THIS DAY · FEB. 21, 2016"
  otd 02-21; take "$TICK" In
  cue "Replay: leader tower, lead-change lower third, the flag, tower pages, then the top four fly into the photo finish card (0.010 s) with a push-in"
  replay replay_daytona16.py --jump --camera
  cue "HOLD: the photo finish card, 0.010 SECONDS"
  checkpoint daytona "$PHOTO" "$TICK"
  sleep "$END_HOLD"
}

# ---------- the run ----------

dry_run_for() {
  case "$1" in
    g7) python3 -I "$HERE/replay_g7.py" --dry-run ;;
    kobe) python3 -I "$HERE/replay_shotchart.py" --dry-run && python3 -I "$HERE/left_panel.py" check ;;
    rams) python3 -I "$HERE/replay_rams_chiefs.py" --dry-run --jump ;;
    brady) python3 -I "$HERE/replay_sb51.py" --dry-run --jump ;;
    ws) python3 -I "$HERE/replay_ws_g1.py" --dry-run --jump ;;
    ohtani) python3 -I "$HERE/replay_nlcs_g4.py" --dry-run --highlights ;;
    daytona) python3 -I "$HERE/replay_daytona16.py" --dry-run --jump ;;
    *) echo "unknown segment $1" >&2; return 1 ;;
  esac
}

# run_demo <segment...>
run_demo() {
  rc_up || exit 1
  python3 -I "$HERE/verify_on_this_day.py" >/dev/null || { echo "The ON THIS DAY data fails its check; not starting." >&2; exit 1; }
  python3 -I "$HERE/slates.py" check >/dev/null || { echo "The slates fail their check (scripts/slates.py check); not starting." >&2; exit 1; }
  [ "$BACKGROUND" = 0 ] || python3 -I "$HERE/backgrounds.py" check >/dev/null || { echo "The background photos fail their check (scripts/backgrounds.py check); not starting." >&2; exit 1; }
  local s
  for s in "$@"; do
    dry_run_for "$s" >/dev/null 2>&1 || { echo "The $s replay dry run failed; not starting." >&2; exit 1; }
  done
  BUG="$(find_actor CCScoreBug)"; TICK="$(find_actor CCTicker)"; LOWER="$(find_actor CCLowerThird)"
  CARD="$(find_actor CCStatCard)"; CHART="$(find_actor CCShotChart)"; FBUG="$(find_actor CCFootballBug)"
  DUEL="$(find_actor CCQBDuel)"; PASS="$(find_actor CCPassChart)"; BBUG="$(find_actor CCBaseballBug)"
  PITCH="$(find_actor CCPitchSequence)"; SPRAY="$(find_actor CCSprayChart)"; TOWER="$(find_actor CCLeaderTower)"
  PHOTO="$(find_actor CCPhotoFinish)"; RIG="$(find_actor CCCameraRig)"; SLATE="$(find_actor CCSlate)"
  PANEL="$(find_actor CCLeftPanel)"
  local g away=""
  for g in "$BUG" "$TICK" "$LOWER" "$CARD" "$CHART" "$FBUG" "$DUEL" "$PASS" "$BBUG" "$PITCH" "$SPRAY" "$TOWER" "$PHOTO" "$SLATE"; do
    [ "$(read_prop "$g" bFacesCamera)" = True ] || away="$away ${g##*.}"
  done
  [ -z "$away" ] || { echo "Facing away from ProgramCamera (Rotation Z must be -90):$away. Not starting." >&2; exit 1; }
  local n="${COUNTDOWN:-3}"
  while [ "$n" -gt 0 ]; do echo "  starting in $n"; sleep 1; n=$((n - 1)); done
  T0="$(now)"
  section "Start: CLEAR"
  clear_all start; sleep "$BREATHE"
  local i=0
  for s in "$@"; do
    i=$((i + 1))
    "seg_$s"
    cue "CLEAR"; clear_all "clear-$s"; sleep "$BREATHE"
  done
  section "End: credits, CLEAR"
  end_slate
  clear_all end
  cue "Done: everything is off air, data live, camera on Program."
}
