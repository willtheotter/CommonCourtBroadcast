#!/usr/bin/env bash
# A ~2.5-minute run of every graphic for a screen recording: each one goes on air, updates, and comes off.
# Talks to 127.0.0.1:30010 only, calling the allowlisted functions (docs/GRAPHICS.md).
#
#   scripts/demo.sh             # 3-second countdown, then the run
#   COUNTDOWN=0 scripts/demo.sh
#
# Data:
#   - Harbor at Summit, Ridgeview at Bayport, Eastport at Lakeside: the common-court web app's own fictional
#     demo games (its demo.ts recordings). Quarter scores are differences of that recording's frames
#     (end of 1st 24-22, half 48-47, end of 3rd 71-72, end of 4th 99-99, final/OT 109-106).
#   - Kobe's 81: the web app's timeline, read in place by replay_shotchart.py (not copied). REPLAY tag on.
#   - Rams 54, Chiefs 51: the end of the game from data/classics/rams_chiefs_2018.json (nflverse, CC BY 4.0),
#     played by replay_rams_chiefs.py --jump into the football bug, QB duel, pass chart and lower third.
#   - 2024 World Series Game 1: the bottom of the 10th from data/classics/ws_2024_g1.json (Retrosheet; its
#     notice is on the pitch card and the spray chart), played by replay_ws_g1.py --jump into the baseball bug,
#     pitch sequence card, spray chart and lower third, ending on Freeman's walk-off grand slam.
#   - 2016 Daytona 500: the last lap from data/classics/daytona500_2016.json (Wikipedia, CC BY-SA 4.0; the credit is
#     on the tower and the card), played by replay_daytona16.py --jump into the leader tower, lower third and photo
#     finish card, ending on Hamlin over Truex by 0.010 s.
# Score bug and shot chart are separate stories, so the score bug is off while the shot chart is up.
#
# Unreal must be open with level Main and all thirteen graphics placed. Keep the editor in front (the ticker's
# crawl follows the frame rate). Start the screen recording, then run this.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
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
ticker() { call "$TICK" UpdateTicker "$(json 'dict(Label="SCORES", Items=a)' "$@")"; }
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
  if ! "$HERE/check_frame.sh" "demo-$name" "$@"; then
    echo "  Checkpoint $name failed (frame: Saved/CCChecks/demo-$name.png); stopping."; exit 1
  fi
}

# at <seconds> <what>: waits until that many seconds after the start, then prints the cue.
T0=0
at() {
  python3 -I -c 'import sys,time; d=float(sys.argv[1])-(time.monotonic()-float(sys.argv[2])); time.sleep(max(0.0,d))' "$1" "$T0"
  printf '%5.1fs  %s\n' "$(python3 -I -c 'import sys,time; print(time.monotonic()-float(sys.argv[1]))' "$T0")" "$2"
}

echo "Clearing all graphics (off air, data live) and loading the first values while hidden..."
for g in "$BUG" "$TICK" "$LOWER" "$CARD" "$CHART" "$FBUG" "$DUEL" "$PASS" "$BBUG" "$PITCH" "$SPRAY" "$TOWER" "$PHOTO"; do
  delayed "$g" false
  take "$g" Out
done
bug SMT 61 HBR 58 "6:44" 3RD
ticker "NBA|HBR 58|SMT 61|3RD 6:44" "NFL|RDG 17|BAY 13|3RD 7:02" "MLS|EPT 1|LKS 1|HALF"
lower "Harbor at Summit" "3RD 2:10 · Summit leads 70–66" LIVE "#B8432F"
card "BY QUARTER" HARBOR "" "#1B5E9E" SUMMIT "" "#B8432F" "1ST|24|22" "2ND|24|25" "3RD|23|25"
chart --payload-period 3
sleep 1.5

n="${COUNTDOWN:-3}"; while [ "$n" -gt 0 ]; do echo "  starting in $n"; sleep 1; n=$((n - 1)); done
T0="$(python3 -I -c 'import time; print(time.monotonic())')"

at 0   "Score bug and ticker on: Harbor 58, Summit 61, 3rd 6:44"
take "$BUG" In; take "$TICK" In
at 4   "Scores move: 66-70, 3rd 2:10 (bug and ticker)"
bug SMT 70 HBR 66 "2:10" 3RD
ticker "NBA|HBR 66|SMT 70|3RD 2:10" "NFL|RDG 17|BAY 20|3RD 1:15" "MLS|EPT 1|LKS 1|HALF"
at 7   "Lower third on: Harbor at Summit, LIVE"
take "$LOWER" In
at 12  "End of 3rd: 71-72 (bug, lower third)"
bug SMT 72 HBR 71 "" "END 3RD"
lower "Harbor at Summit" "END 3RD · Summit leads 72–71" LIVE "#B8432F"
at 16  "Lower third off"
take "$LOWER" Out
at 17  "Stat card on: scoring by quarter"
take "$CARD" In
at 22  "Final/OT 109-106: 4th and OT rows join the card; bug and ticker go final"
card "BY QUARTER" HARBOR "" "#1B5E9E" SUMMIT "" "#B8432F" "1ST|24|22" "2ND|24|25" "3RD|23|25" "4TH|28|27" "OT|10|7"
bug SMT 106 HBR 109 "" "FINAL/OT"
ticker "NBA|HBR 109|SMT 106|FINAL/OT" "NFL|RDG 27|BAY 23|FINAL" "MLS|EPT 2|LKS 2|FINAL"
at 27  "Stat card and score bug off"
take "$CARD" Out; take "$BUG" Out
at 28  "Shot chart on: Kobe's 81, end of the 3rd (FG 21-33), REPLAY"
take "$CHART" In
t=30
for fga in $(seq 34 46); do
  at "$t" "  Kobe shot $fga of 46"
  chart --payload-fga "$fga"
  t="$(python3 -I -c "print($t + 1.1)")"
done
at 45  "  Final free throws: FG 28-46, 3PT 7-13, FT 18-20 (81 pts)"
chart --payload-period 4
checkpoint kobe "$CHART" "$TICK"
at 47  "DATA DELAYED on the ticker and the shot chart"
delayed "$TICK" true; delayed "$CHART" true
at 51  "Data restored"
delayed "$TICK" false; delayed "$CHART" false
at 53  "Shot chart off"
take "$CHART" Out
at 55  "Ticker off"
take "$TICK" Out
at 57  "Rams 54, Chiefs 51 from Q4 2:55 at 20x: football bug, QB duel / pass chart, TD lower thirds (REPLAY)"
python3 -I "$HERE/replay_rams_chiefs.py" --jump | sed -n '/Ground truth/,$p' | sed 's/^/        /'
checkpoint football "$FBUG" "$DUEL"
at 75  "Football graphics off"
take "$FBUG" Out; take "$DUEL" Out; take "$PASS" Out
at 78  "World Series Game 1 from the bottom of the 10th at 20x: baseball bug, pitch card / spray chart, slam lower third (REPLAY)"
python3 -I "$HERE/replay_ws_g1.py" --jump | sed -n '/Ground truth/,$p' | sed 's/^/        /'
checkpoint baseball "$BBUG" "$SPRAY"
at 122 "Baseball graphics off"
take "$BBUG" Out; take "$PITCH" Out; take "$SPRAY" Out
at 124 "Daytona 500 2016, the last lap at 20x: leader tower, lead-change lower third, photo finish card (REPLAY)"
python3 -I "$HERE/replay_daytona16.py" --jump | sed -n '/Ground truth/,$p' | sed 's/^/        /'
checkpoint racing "$TOWER" "$PHOTO"
at 150 "Racing graphics off"
take "$TOWER" Out; take "$PHOTO" Out
at 152 "Done: everything is off air."
