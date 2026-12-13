#!/usr/bin/env bash
# The operator's rundown: one key per item. Replays run at 3x with key moments held 11 s; Ctrl+C stops the item
# that's running (the graphics keep what they show) and returns here.
#
#   scripts/rundown.sh          # interactive: press a key
#   scripts/rundown.sh C        # run keys in order, without the menu (e.g. "C 6 C")
#
#   1  Game 7, 2016 NBA Finals (the 4th quarter)        5  World Series 2024 Game 1 (bottom of the 10th)
#   2  Kobe's 81 (the 4th quarter)                      6  Ohtani, 2025 NLCS Game 4 (highlights)
#   3  Rams 54, Chiefs 51 (from Q4 2:55)                7  Daytona 500, 2016 (the last lap)
#   4  Super Bowl LI (from the tying drive, through OT)
#   C  CLEAR: everything off air, DATA DELAYED off, camera to Program, empty-frame check (scripts/clear_all.sh)
#   D  dry-run every replay (no Unreal needed)
#   Q  quit
#
# Talks to 127.0.0.1:30010 only, through the scripts it runs.
HERE="$(cd "$(dirname "$0")" && pwd)"
SPEED=3
HOLD=11
py() { python3 -I "$HERE/$1" "${@:2}"; }

run_key() {
  case "$1" in
    1) py replay_g7.py --speed "$SPEED" --hold "$HOLD" ;;
    2) py replay_shotchart.py --speed "$SPEED" --from 4 ;;
    3) py replay_rams_chiefs.py --jump --speed "$SPEED" --hold "$HOLD" ;;
    4) py replay_sb51.py --jump --speed "$SPEED" --hold "$HOLD" ;;
    5) py replay_ws_g1.py --jump --speed "$SPEED" --hold "$HOLD" ;;
    6) py replay_nlcs_g4.py --highlights --speed "$SPEED" --hold "$HOLD" ;;
    7) py replay_daytona16.py --jump --speed "$SPEED" ;;
    c|C) "$HERE/clear_all.sh" ;;
    d|D) local s f=0
         for s in "replay_g7.py" "replay_shotchart.py" "replay_rams_chiefs.py --jump" "replay_sb51.py --jump" \
                  "replay_ws_g1.py --jump" "replay_nlcs_g4.py --highlights" "replay_daytona16.py --jump"; do
           if py $s --dry-run >/dev/null 2>&1; then echo "  ok   $s"; else echo "  FAIL $s"; f=1; fi
         done
         return "$f" ;;
    q|Q) exit 0 ;;
    *) echo "  (no item on key '$1')"; return 2 ;;
  esac
}

menu() {
  sed -n '/^#   1 /,/^#   Q /p' "$0" | sed 's/^#//'
}

if [ $# -gt 0 ]; then
  for k in "$@"; do echo "== $k"; run_key "$k" || exit $?; done
  exit 0
fi
trap 'echo "  (stopped)"' INT   # Ctrl+C stops the running item, not the rundown
while true; do
  echo; menu; printf 'key> '
  IFS= read -rsn1 k || exit 0
  echo "$k"
  run_key "$k"; echo "  [$k done: exit $?]"
done
