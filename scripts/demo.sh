#!/usr/bin/env bash
# A ~6-minute run of every graphic for a screen recording: each one goes on air, updates, and comes off.
# It starts and ends with everything cleared (off air, DATA DELAYED off) and clears between sports; each classic
# opens with a section lower third (REPLAY), replays run at 5x, and the key moments hold 7 s. A frame check
# (scripts/check_frame.sh) runs after each section and stops the demo on a failure; frames are saved to
# Saved/CCChecks/demo-<name>.png.
# Talks to 127.0.0.1:30010 only, calling the allowlisted functions (docs/GRAPHICS.md).
#
#   scripts/demo.sh             # 3-second countdown, then the run
#   COUNTDOWN=0 scripts/demo.sh
#
# Data:
#   - 2016 NBA Finals Game 7: facts only from Wikipedia ("2016 NBA Finals", "The Block (basketball)", CC BY-SA 4.0;
#     the credit is on the opener lower third), played by replay_g7.py --speed 5 --hold 7 into the score bug, lower
#     third and stat card (docs/G7.md).
#   - ON THIS DAY: during each classic the ticker crawls that day's news from Wikipedia's Current events portal
#     (data/on_this_day.json, CC BY-SA 4.0; the credit crawls after the last item; docs/ON_THIS_DAY.md).
#   - Kobe's 81: the web app's timeline, read in place by replay_shotchart.py (not copied). REPLAY tag on.
#   - Rams 54, Chiefs 51: the end of the game from data/classics/rams_chiefs_2018.json (nflverse, CC BY 4.0),
#     played by replay_rams_chiefs.py --jump --speed 5 --hold 7 into the football bug, QB duel, pass chart and
#     lower third.
#   - 2024 World Series Game 1: the bottom of the 10th from data/classics/ws_2024_g1.json (Retrosheet; its
#     notice is on the pitch card and the spray chart), played by replay_ws_g1.py --jump --speed 5 --hold 7 into the baseball bug,
#     pitch sequence card, spray chart and lower third, ending on Freeman's walk-off grand slam.
#   - 2016 Daytona 500: the last lap from data/classics/daytona500_2016.json (Wikipedia, CC BY-SA 4.0; the credit is
#     on the tower and the card), played by replay_daytona16.py --jump --speed 5 into the leader tower, lower third and photo
#     finish card, ending on Hamlin over Truex by 0.010 s.
#
# Unreal must be open with level Main and all thirteen graphics placed. Keep the editor in front (the ticker's
# crawl follows the frame rate). Start the screen recording, then run this.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
python3 -I "$HERE/verify_on_this_day.py" >/dev/null || { echo "The ON THIS DAY data fails its check; not starting." >&2; exit 1; }
python3 -I "$HERE/replay_g7.py" --dry-run >/dev/null || { echo "The Game 7 replay dry run failed; not starting." >&2; exit 1; }
python3 -I "$HERE/replay_shotchart.py" --dry-run >/dev/null || { echo "The Kobe replay dry run failed; not starting." >&2; exit 1; }
python3 -I "$HERE/replay_rams_chiefs.py" --dry-run --jump >/dev/null || { echo "The Rams-Chiefs replay dry run failed; not starting." >&2; exit 1; }
python3 -I "$HERE/replay_ws_g1.py" --dry-run --jump >/dev/null || { echo "The World Series replay dry run failed; not starting." >&2; exit 1; }
python3 -I "$HERE/replay_daytona16.py" --dry-run --jump >/dev/null || { echo "The Daytona replay dry run failed; not starting." >&2; exit 1; }

BUG="$(find_actor CCScoreBug_1 2>/dev/null || find_actor CCScoreBug)" || exit 1
TICK="$(find_actor CCTicker)" || exit 1
LOWER="$(find_actor CCLowerThird)" || exit 1
CARD="$(find_actor CCStatCard)" || exit 1
CHART="$(find_actor CCShotChart)" || exit 1
FBUG="$(find_actor CCFootballBug)" || exit 1
DUEL="$(find_actor CCQBDuel)" || exit 1
PASS="$(find_actor CCPassChart)" || exit 1
BBUG="$(find_actor CCBaseballBug)" || exit 1
PITCH="$(find_actor CCPitchSequence)" || exit 1
SPRAY="$(find_actor CCSprayChart)" || exit 1
TOWER="$(find_actor CCLeaderTower)" || exit 1
PHOTO="$(find_actor CCPhotoFinish)" || exit 1

# call <object> <function> <json>: stops the demo if anything is refused.
call() {
  local out; out="$(rc_call "$1" "$2" "$3" 2>&1)" || true
  grep -q '^HTTP 200$' <<<"$out" || { echo "  $2 on ${1##*.} failed:"; sed 's/^/    /' <<<"$out"; exit 1; }
}
bug()    { call "$BUG" UpdateScoreBug "$(json 'dict(zip(["Home","HomeScore","Away","AwayScore","Clock","Status"], a))' "$@")"; }
# otd <MM-DD>: the ON THIS DAY crawl for that Classic's date (scripts/on_this_day.py).
otd() { call "$TICK" UpdateCrawl "$(python3 -I "$HERE/on_this_day.py" "$1")"; }
lower()  { call "$LOWER" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "$@")"; }
card()   { call "$CARD" UpdateStatCard "$(json 'dict(zip(["Title","AwayLabel","AwaySub","AwayColor","HomeLabel","HomeSub","HomeColor"], a[:7]), Stats=a[7:])' "$@")"; }
chart()  { call "$CHART" UpdateShotChart "$(python3 -I "$HERE/replay_shotchart.py" "$@")"; }
# take <object> In|Out: a refused TakeIn (overlap, facing away) answers HTTP 200, so read what it did.
take() {
  call "$1" "Take$2" '{}'
  if [ "$2" = In ]; then
    local r; r="$(read_prop "$1" LastTakeIn)"
    case "$r" in "on air"*) ;; *) echo "  TakeIn on ${1##*.}: $r (see the editor log); stopping."; exit 1;; esac
  fi
}
delayed() { call "$1" SetDataDelayed "{\"bDelayed\": $2}"; }
# checkpoint <name> <expected on air...|none>: a frame through ProgramCamera (scripts/check_frame.sh, saved to
# Saved/CCChecks/demo-<name>.png) must hold exactly those graphics, all text drawn as letters, nothing of an
# off-air graphic, no overlaps and no stray ink. Stops the demo on a failure.
checkpoint() {
  local name="$1"; shift
  sleep 1.2   # a settled frame: any TakeIn / TakeOut animation (0.4-1 s) has finished
  if ! "$HERE/check_frame.sh" "demo-$name" "$@"; then
    echo "  Checkpoint $name failed (frame: Saved/CCChecks/demo-$name.png); stopping."; exit 1
  fi
}

ALLG=("$BUG" "$TICK" "$LOWER" "$CARD" "$CHART" "$FBUG" "$DUEL" "$PASS" "$BBUG" "$PITCH" "$SPRAY" "$TOWER" "$PHOTO")
REPLAY_SPEED=5   # replays at 5x
HOLD=7           # seconds on each key moment

# Time: T0 is the start of the run, S0 the start of the current section. Every cue prints the run's elapsed time.
T0=0; S0=0
now() { python3 -I -c 'import time; print(time.monotonic())'; }
elapsed() { python3 -I -c 'import sys,time; print(f"{time.monotonic()-float(sys.argv[1]):5.1f}s")' "$T0"; }
cue() { printf '%s  %s\n' "$(elapsed)" "$1"; }
# at <seconds> <what>: waits until that many seconds after the start of the section, then prints the cue.
at() {
  python3 -I -c 'import sys,time; d=float(sys.argv[1])-(time.monotonic()-float(sys.argv[2])); time.sleep(max(0.0,d))' "$1" "$S0"
  cue "$2"
}
section() { S0="$(now)"; cue "== $1"; }
# clear_all <checkpoint name>: everything off air, DATA DELAYED off on all, then an empty frame must check clean.
clear_all() {
  local g
  for g in "${ALLG[@]}"; do delayed "$g" false; take "$g" Out; done
  checkpoint "$1" none
}
# section_lower <headline> <subtitle>: the lower third that opens a sport, REPLAY tag, 5 s.
section_lower() {
  lower "$1" "$2" REPLAY ""
  take "$LOWER" In
  sleep 5
  take "$LOWER" Out
  sleep 1
}
# replay <script> <args...>: runs a replay at REPLAY_SPEED, prints its ground-truth check; a failure stops the demo.
replay() {
  local script="$1"; shift
  python3 -I "$HERE/$script" --speed "$REPLAY_SPEED" "$@" | sed -n '/Ground truth/,$p' | sed 's/^/        /'
}

away=""
for g in "${ALLG[@]}"; do [ "$(read_prop "$g" bFacesCamera)" = True ] || away="$away ${g##*.}"; done
if [ -n "$away" ]; then
  echo "Facing away from ProgramCamera (Rotation Z must be -90; docs/GRAPHICS.md#slots):$away. Not starting." >&2; exit 1
fi
echo "Clearing all graphics (off air, data live)..."
for g in "${ALLG[@]}"; do delayed "$g" false; take "$g" Out; done
sleep 1.2
n="${COUNTDOWN:-3}"; while [ "$n" -gt 0 ]; do echo "  starting in $n"; sleep 1; n=$((n - 1)); done
T0="$(now)"

section "Start: clear all"
checkpoint start none
chart --payload-period 3

section "Basketball classic: 2016 NBA Finals Game 7, ${REPLAY_SPEED}x"
cue "Ticker on: ON THIS DAY · JUNE 19, 2016 (that day's news)"
otd 06-19; take "$TICK" In
cue "Replay: opener lower third (credit, REPLAY), bug through the quarters, then the 4th: HOLD ${HOLD}s on THE BLOCK and THE SHOT, THE STOP, FINAL with the stat card"
replay replay_g7.py --hold "$HOLD"
cue "HOLD: FINAL 93-89 and the stat card"
checkpoint g7 "$BUG" "$CARD" "$TICK"
sleep "$HOLD"
cue "Clear all"
clear_all clear-g7

section "Basketball classic: Kobe Bryant's 81"
at 1   "Section lower third: KOBE BRYANT · 81 POINTS, REPLAY"
section_lower "KOBE BRYANT · 81 POINTS" "CLASSIC · LAKERS 122, RAPTORS 104 · JAN 22, 2006"
otd 01-22
at 7   "Shot chart on: end of the 3rd (FG 21-33), REPLAY; ticker on: ON THIS DAY · JAN. 22, 2006"
take "$CHART" In; take "$TICK" In
t=10
for fga in $(seq 34 46); do
  at "$t" "  Kobe shot $fga of 46"
  chart --payload-fga "$fga"
  t="$(python3 -I -c "print($t + 1.8)")"
done
at 34  "  Final free throws. HOLD: FG 28-46, 3PT 7-13, FT 18-20 (81 pts)"
chart --payload-period 4
at 36  "Checkpoint on Kobe's final line"
checkpoint kobe "$CHART" "$TICK"
at 42  "DATA DELAYED on the ticker and the shot chart (both hold what they show)"
delayed "$TICK" true; delayed "$CHART" true
at 46  "Data restored"
delayed "$TICK" false; delayed "$CHART" false
at 49  "Shot chart and ticker off; clear all"
clear_all clear-basketball

section "Football classic: Rams 54, Chiefs 51 from Q4 2:55, ${REPLAY_SPEED}x"
section_lower "RAMS 54, CHIEFS 51" "CLASSIC · NOV 19, 2018 · LOS ANGELES MEMORIAL COLISEUM"
cue "Ticker on: ON THIS DAY · NOV. 19, 2018"
otd 11-19; take "$TICK" In
cue "Replay: football bug, QB duel / pass chart, TD lower thirds; HOLD ${HOLD}s on Everett's 40-yd TD"
replay replay_rams_chiefs.py --jump --hold "$HOLD"
cue "HOLD: FINAL, the QB duel's final lines"
checkpoint football "$FBUG" "$DUEL" "$TICK"
sleep "$HOLD"
cue "Clear all"
clear_all clear-football

section "Baseball classic: 2024 World Series Game 1, bottom of the 10th, ${REPLAY_SPEED}x"
section_lower "WORLD SERIES GAME 1" "CLASSIC · YANKEES AT DODGERS · OCT 25, 2024"
cue "Ticker on: ON THIS DAY · OCT. 25, 2024"
otd 10-25; take "$TICK" In
cue "Replay: baseball bug, pitch card; HOLD ${HOLD}s on Freeman's slam (pitch card, FINAL/10), then the spray chart"
replay replay_ws_g1.py --jump --hold "$HOLD"
cue "HOLD: the spray chart with the slam outlined, FINAL/10"
checkpoint baseball "$BBUG" "$SPRAY" "$TICK"
sleep "$HOLD"
cue "Clear all"
clear_all clear-baseball

section "Racing classic: 2016 Daytona 500, the last lap, ${REPLAY_SPEED}x"
section_lower "2016 DAYTONA 500" "CLASSIC · FEB 21, 2016 · DAYTONA INTERNATIONAL SPEEDWAY"
cue "Ticker on: ON THIS DAY · FEB. 21, 2016"
otd 02-21; take "$TICK" In
cue "Replay: leader tower, lead-change lower third, the flag, the photo finish card (0.010 s), tower pages"
replay replay_daytona16.py --jump
cue "HOLD: the photo finish card, 0.010 SECONDS"
checkpoint racing "$TOWER" "$PHOTO" "$TICK"
sleep 3
cue "End: clear all"
clear_all end
cue "Done: everything is off air, data live."
