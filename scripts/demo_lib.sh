#!/usr/bin/env bash
# The demo videos' segments, one per Classic, shared by demo.sh and demo_<sport>.sh. Source it; don't run it.
#
#   run_demo g7 kobe            # CLEAR, Game 7, CLEAR, Kobe's 81, CLEAR
#
# Segments: g7 kobe rams brady ws ohtani daytona. Each one:
#   - opens on a full-frame title slate, 6 s: CLASSIC · <event> · <date> · <venue>, REPLAY tag, all from the
#     data files (scripts/slates.py); Game 7, Super Bowl LI and the NLCS then have their replay's own opener lower
#     third with its data credit;
#   - crawls that Classic's ON THIS DAY sports news on the ticker (data/on_this_day.json: the Sports section of
#     Wikipedia's Current events page; no crawl on a date without sports items);
#   - plays its replay at its own speed (seg_pace) with --camera: slow push-ins on the key moments, which hold 6 s (Kobe's 81: the
#     camera orbits the court on the final line);
#   - ends on a frame check of its final state (scripts/check_frame.sh), held until the segment's time budget is up
#     (seg_pace; 6 s at least). DEMO_TOTAL (demo.sh: 11:11) holds the end slate until the run ends on time.
# After the last segment, an end slate lists every data credit in full, and the background clip credits.
# Backgrounds: each slate first puts up that Classic's clip (aerial video of the venue or city, or a slow push across
# an aerial photo; blurred, darkened, looping; its credit in the credit strip, and as a line on the slate); CLEAR
# fades it to black. Credits: one strip above the ticker lists every
# credit on screen (scripts/credits.py gives each graphic its segment's data credit). BACKGROUND=0 runs on plain black (no background credits).
# run_demo dry-runs every replay it will use first, then CLEARs (scripts/clear_all.sh: everything off air,
# DATA DELAYED off, camera to Program, empty-frame check) at the start, between segments and at the end. Any
# failure stops the run. Every cue prints the elapsed time; frames go to Saved/CCChecks/demo-<name>.png.
#
# Unreal must be open with level Main, all fourteen graphics (the slate too) and the CC Camera Rig placed. Keep the editor in
# front (the crawl and the camera follow the frame rate). Talks to 127.0.0.1:30010 only.
set -euo pipefail
HERE="${HERE:-$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)}"
. "$HERE/rc_lib.sh"

REPLAY_SPEED=4   # each segment sets its own (seg_pace); scripts/pacing.py: cards and lower thirds stay on 6.5 s or more
HOLD=6           # seconds on each key moment
END_HOLD=6       # seconds at least on each segment's final state (held to its budget: hold_end)
BREATHE=2        # seconds of empty frame after each CLEAR, before the next title card
BUDGET=0         # the current segment's time budget (seg_pace)
# FIT_PASS=1 (scripts/check_text_fit.sh): every segment at 20x, no budgets, short holds, and a failed check
# doesn't stop the run, so one pass collects every text the editor finds outside its plate.
if [ "${FIT_PASS:-0}" = 1 ]; then HOLD=2; END_HOLD=1; VIEW_HOLD=3; fi
VIEW_HOLD=6      # seconds a chart holds a view before it transforms
# Background clips behind the graphics (venue or city, data/backgrounds.json): on by default; BACKGROUND=0 runs
# on plain black, for overlays and keying.
BACKGROUND="${BACKGROUND:-1}"
PHOTOS=(); [ "$BACKGROUND" = 0 ] || PHOTOS=(--photos)

# call <object> <function> <json>: stops the demo if anything is refused.
call() {
  local out; out="$(rc_call "$1" "$2" "$3" 2>&1)" || true
  grep -q '^HTTP 200$' <<<"$out" || { echo "  $2 on ${1##*.} failed:"; sed 's/^/    /' <<<"$out"; exit 1; }
}
lower()  { call "$LOWER" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "$@")"; }
# otd <mm-dd>: that date's ON THIS DAY sports crawl on the ticker; a date with no sports items has no crawl, so TK
# (the ticker, as checkpoints and takes use it) is empty for that segment and the ticker stays off.
TK=""
otd()    { local p; p="$(python3 -I "$HERE/on_this_day.py" "$1")"
           if [ -n "$p" ]; then call "$TICK" UpdateCrawl "$p"; TK="$TICK"; else TK=""; cue "  (no sports items for $1 on Wikipedia's Current events page: no crawl)"; fi; }
take_tk() { [ -z "$TK" ] || take "$TK" In; }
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
  local a keep=(); for a in "$@"; do [ -z "$a" ] || keep+=("$a"); done; set -- ${keep[@]+"${keep[@]}"}   # an empty TK: no ticker
  sleep 1.2   # a settled frame: TakeIn / TakeOut animations (0.4-1 s) have finished
  "$HERE/check_frame.sh" "demo-$name" "$@" | grep -v "INFO frame" || { echo "  Checkpoint $name failed (Saved/CCChecks/demo-$name.png); stopping."; [ "${FIT_PASS:-0}" = 1 ] || exit 1; }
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
# seg_pace <segment>: its replay speed and its time budget in seconds, from its first cue (the title slate) to the
# end of its final hold (the CLEAR after it is not included). The same in demo.sh and the four sport videos.
# README "Time budgets". Key moments hold $HOLD s; every graphic stays on air 6 s or more (scripts/pacing.py).
seg_pace() {
  case "$1" in
    g7)      REPLAY_SPEED=20; BUDGET=97 ;;
    kobe)    REPLAY_SPEED=4;  BUDGET=78 ;;
    rams)    REPLAY_SPEED=10; BUDGET=57 ;;
    brady)   REPLAY_SPEED=20; BUDGET=96 ;;
    ws)      REPLAY_SPEED=10; BUDGET=88 ;;
    ohtani)  REPLAY_SPEED=10; BUDGET=121 ;;
    daytona) REPLAY_SPEED=10; BUDGET=63 ;;
    *) echo "unknown segment $1" >&2; return 1 ;;
  esac
  if [ "${FIT_PASS:-0}" = 1 ]; then REPLAY_SPEED=20; BUDGET=0; fi
}
# hold_end: the segment's final state stays on until its budget is up, $END_HOLD s at least.
hold_end() {
  local used; used="$(python3 -I -c 'import sys,time; print(f"{time.monotonic()-float(sys.argv[1]):.1f}")' "$S0")"
  local wait; wait="$(python3 -I -c 'import sys; print(f"{max(float(sys.argv[3]), float(sys.argv[2]) - float(sys.argv[1])):.1f}")' "$used" "$BUDGET" "$END_HOLD")"
  cue "  held ${wait} s: the segment used ${used} s of its ${BUDGET} s budget$(python3 -I -c 'import sys; o=float(sys.argv[1])+float(sys.argv[2])-float(sys.argv[3]); print(f" (OVER by {o:.1f} s)" if o > 0.5 else "")' "$used" "$wait" "$BUDGET")"
  sleep "$wait"
}
# Unreal throttles when it isn't the front app (animations and the camera fall behind): each segment brings it back.
front() { [ "$(uname)" = Darwin ] && osascript -e 'tell application "UnrealEditor" to activate' >/dev/null 2>&1 || true; }
section() { front; S0="$(now)"; cue "== $1"; }
# slate <classic>: the full-frame title slate that opens a Classic (scripts/slates.py open <classic>), checked
# (title safe, text size) while it's up, 6 s in all.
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
  local up; up="$(now)"
  take "$SLATE" In
  checkpoint "slate-$1" "$SLATE"
  python3 -I -c 'import sys,time; time.sleep(max(0.0, 6.0 - (time.monotonic() - float(sys.argv[1]))))' "$up"   # on air 6 s at least
  take "$SLATE" Out
  sleep 0.6
}
# seg_credits <segment>: each graphic's data credit for this segment (scripts/credits.py), listed in the credit strip
# above the ticker while the graphic is on air; graphics whose update carries its own credit get "".
seg_credits() {
  local cls j
  while IFS=$'\t' read -r cls j; do
    call "$(find_actor "$cls")" SetCredit "$j"
  done < <(python3 -I "$HERE/credits.py" "$1")
}
# end_slate: every data credit, in full: 7 s at least, and with DEMO_TOTAL (seconds) until the run can end on time
# (the final CLEAR takes about END_CLEAR s).
END_CLEAR=4.5
end_slate() {
  cue "End slate: DATA CREDITS, every credit line in full"
  call "$SLATE" UpdateSlate "$(python3 -I "$HERE/slates.py" credits ${PHOTOS[@]+"${PHOTOS[@]}"})"
  take "$SLATE" In
  checkpoint credits "$SLATE"
  local wait; wait="$(python3 -I -c 'import sys,time; t0,total=float(sys.argv[1]),float(sys.argv[2]); print(f"{max(7.0, t0 + total - float(sys.argv[3]) - 0.6 - time.monotonic()) if total > 0 else 7.0:.1f}")' "$T0" "${DEMO_TOTAL:-0}" "$END_CLEAR")"
  cue "  end slate held ${wait} s"
  sleep "$wait"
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
  if [ -s "$peaks" ]; then echo "  A push-in's peak frame failed (above, Saved/CCChecks/peak-*.png); stopping."; [ "${FIT_PASS:-0}" = 1 ] || exit 1; fi
}

# ---------- segments ----------

seg_g7() {
  section "Basketball classic: 2016 NBA Finals Game 7, ${REPLAY_SPEED}x"
  slate g7
  seg_credits g7
  cue "ON THIS DAY · JUNE 19, 2016 (sports, if any)"
  otd 06-19; take_tk
  python3 -I "$HERE/g7_last5.py" check >/dev/null || { echo "  The last-5:00 shots fail their check (scripts/g7_last5.py check); stopping."; exit 1; }
  cue "Replay: opener lower third (Wikipedia credit), the bug through the quarters, then the 4th; push-ins and ${HOLD} s on THE BLOCK and THE SHOT; after THE SHOT both teams' last-5:00 shots on the right card (ESPN play-by-play; Cavaliers wine, Warriors blue), checked as g7-last5; FINAL with the stat card"
  replay replay_g7.py --hold "$HOLD" --camera --last5 --check-name demo-g7-last5 --ticker "$TK"
  expect_shown_teams
  cue "HOLD: FINAL 93-89 and the stat card"
  checkpoint g7 "$BUG" "$CARD" "$TK" "$PANEL"
  hold_end
}

# expect_shown_teams: the chart's team rows, read back, are the data's (they add up: g7_last5.py check).
expect_shown_teams() {
  local want got; want="$(python3 -I "$HERE/g7_last5.py" payload | python3 -I -c 'import json,sys; print(json.dumps(json.load(sys.stdin)["Teams"]))')"
  got="$(read_prop "$CHART" ShownTeams)"
  python3 -I -c 'import json,sys; sys.exit(0 if json.loads(sys.argv[1]) == json.loads(sys.argv[2]) else 1)' "$want" "$got" \
    || { echo "  The chart shows $got, not $want; stopping."; exit 1; }
  echo "  ok: chart teams $got"
}

seg_kobe() {
  section "Basketball classic: Kobe Bryant's 81"
  slate kobe
  seg_credits kobe
  otd 01-22
  at 7 "Shot chart on: end of the 3rd (FG 21-33), REPLAY"
  chart --payload-period 3
  kobe --period 3
  call "$CHART" SetTeamAccent "$(python3 -I "$HERE/team_colors.py" accent LAL)"
  call "$PANEL" SetTeamAccent "$(python3 -I "$HERE/team_colors.py" accent LAL)"
  call "$BUG" SetTeamColors "$(python3 -I "$HERE/team_colors.py" stripes TOR LAL)"
  take "$BUG" In; take "$CHART" In; take_tk; take "$PANEL" In
  local t=16 fga
  for fga in $(seq 34 46); do
    at "$t" "  Kobe shot $fga of 46"
    chart --payload-fga "$fga"
    kobe --fga "$fga"
    t="$(python3 -I -c "print($t + 2.5)")"
  done
  at 50 "  Final free throws: FG 28-46, 3PT 7-13, FT 18-20 (81 pts); the camera orbits the court"
  chart --payload-period 4
  kobe --period 4
  call "$RIG" CameraMove '{"Preset": "OrbitCourt", "Focus": ""}'
  checkpoint kobe "$BUG" "$CHART" "$TK" "$PANEL"   # waits for the orbit to end on the program frame
  cue "  DATA DELAYED on the shot chart (and the ticker, if it has a crawl): each holds what it shows"
  [ -z "$TK" ] || delayed "$TK" true; delayed "$CHART" true
  sleep 4
  cue "  Data restored"
  [ -z "$TK" ] || delayed "$TK" false; delayed "$CHART" false
  sleep "$VIEW_HOLD"
  cue "  The same 46 shots by area: the markers glide to RIM, PAINT, MID-RANGE, CORNER 3, ABOVE THE BREAK 3"
  call "$CHART" Transform '{"View": "Zones"}'
  checkpoint kobe-zones "$BUG" "$CHART" "$TK" "$PANEL"
  hold_end
}

seg_rams() {
  section "Football classic: Rams 54, Chiefs 51 from Q4 2:55, ${REPLAY_SPEED}x"
  slate rams
  seg_credits rams
  cue "ON THIS DAY · NOV. 19, 2018 (sports, if any)"
  otd 11-19; take_tk
  cue "Replay: football bug, QB duel / pass chart, TD lower thirds; push-in and ${HOLD} s on Everett's 40-yd TD"
  replay replay_rams_chiefs.py --jump --hold "$HOLD" --camera
  cue "HOLD: FINAL, the QB duel's final lines"
  checkpoint rams "$FBUG" "$DUEL" "$TK" "$PANEL"
  sleep "$END_HOLD"
  cue "  Mahomes' pass chart, then the same attempts as SHORT / MEDIUM / DEEP"
  take "$DUEL" Out
  take "$PASS" In
  sleep "$VIEW_HOLD"
  call "$PASS" Transform '{"View": "Depth"}'
  checkpoint rams-depth "$FBUG" "$PASS" "$TK" "$PANEL"
  hold_end
}

seg_brady() {
  section "Football classic: Super Bowl LI (Brady), from the tying drive through overtime, ${REPLAY_SPEED}x"
  slate sb51
  seg_credits brady
  cue "ON THIS DAY · FEB. 5, 2017 (sports, if any)"
  otd 02-05; take_tk
  cue "Replay: opener lower third (nflverse credit), football bug, Brady's pass chart / QB line card; push-ins and ${HOLD} s on the tying 2-pt catch and the OT touchdown; FINAL/OT, White's line, 31 STRAIGHT POINTS, FIRST SUPER BOWL DECIDED IN OT"
  replay replay_sb51.py --jump --hold "$HOLD" --camera
  cue "HOLD: FINAL/OT 34-28 and James White's line"
  checkpoint brady "$FBUG" "$CARD" "$TK" "$PANEL"
  hold_end
}

seg_ws() {
  section "Baseball classic: 2024 World Series Game 1, bottom of the 10th, ${REPLAY_SPEED}x"
  slate ws
  seg_credits ws
  cue "ON THIS DAY · OCT. 25, 2024 (sports, if any)"
  otd 10-25; take_tk
  cue "Replay: baseball bug, pitch card; push-in and ${HOLD} s on Freeman's slam (FINAL/10), then the spray chart"
  replay replay_ws_g1.py --jump --hold "$HOLD" --camera
  cue "HOLD: the spray chart with the slam outlined, FINAL/10"
  checkpoint ws "$BBUG" "$SPRAY" "$TK" "$PANEL"
  sleep "$VIEW_HOLD"
  cue "  The same balls in play by hit type: each flies into its column, the counts count up"
  call "$SPRAY" Transform '{"View": "Totals"}'
  checkpoint ws-totals "$BBUG" "$SPRAY" "$TK" "$PANEL"
  hold_end
}

seg_ohtani() {
  section "Baseball classic: Ohtani, 2025 NLCS Game 4, highlights, ${REPLAY_SPEED}x"
  slate nlcs
  seg_credits ohtani
  cue "ON THIS DAY · OCT. 17, 2025 (sports, if any)"
  otd 10-17; take_tk
  cue "Replay: opener lower third (Retrosheet), baseball bug, pitch card, his spray chart; push-ins and ${HOLD} s on each home run, the 10th strikeout and his exit; FINAL, the two-way line, SWEEP 4-0 · NLCS MVP, FIRST PITCHER WITH 3 HR, 10 K"
  replay replay_nlcs_g4.py --highlights --hold "$HOLD" --camera
  cue "HOLD: FINAL 5-1 and his two-way line"
  checkpoint ohtani "$BBUG" "$CARD" "$TK" "$PANEL"
  hold_end
}

seg_daytona() {
  section "Racing classic: 2016 Daytona 500, the last lap, ${REPLAY_SPEED}x"
  slate daytona
  seg_credits daytona
  cue "ON THIS DAY · FEB. 21, 2016 (sports, if any)"
  otd 02-21; take_tk
  cue "Replay: leader tower, lead-change lower third, the flag, tower pages, then the top four fly into the photo finish card (0.010 s) with a push-in"
  replay replay_daytona16.py --jump --camera
  cue "HOLD: the photo finish card, 0.010 SECONDS"
  checkpoint daytona "$PHOTO" "$TK"
  hold_end
}

# ---------- the run ----------

dry_run_for() {
  case "$1" in
    g7) python3 -I "$HERE/replay_g7.py" --dry-run --last5 && python3 -I "$HERE/g7_last5.py" check >/dev/null ;;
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
  python3 -I "$HERE/credits.py" check >/dev/null || { echo "A credit doesn't fit the credit strip (scripts/credits.py check); not starting." >&2; exit 1; }
  [ "$BACKGROUND" = 0 ] || python3 -I "$HERE/backgrounds.py" check >/dev/null || { echo "The background clips fail their check (scripts/backgrounds.py check); not starting." >&2; exit 1; }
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
  T0="$(now)"   # the run's clock starts at "starting in"
  while [ "$n" -gt 0 ]; do cue "starting in $n"; sleep 1; n=$((n - 1)); done
  export CC_REQUIRE_CREDITS=1   # every graphic on air must list a data credit in the strip (scripts/frame_report.py)
  section "Start: CLEAR"
  clear_all start; sleep "$BREATHE"
  local i=0
  for s in "$@"; do
    i=$((i + 1))
    seg_pace "$s"
    "seg_$s"
    front; cue "CLEAR"; clear_all "clear-$s"; sleep "$BREATHE"
  done
  section "End: credits, CLEAR"
  end_slate
  front; clear_all end
  cue "Done: everything is off air, data live, camera on Program.$([ -z "${DEMO_TOTAL:-}" ] || python3 -I -c 'import sys; t=int(sys.argv[1]); print(f" Target {t // 60}:{t % 60:02d}.")' "$DEMO_TOTAL")"
}
