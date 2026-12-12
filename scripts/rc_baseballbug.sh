#!/usr/bin/env bash
# Remote Control helpers for the baseball score bug (ACCBaseballBug). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/BASEBALLBUG.md).
#
#   scripts/rc_baseballbug.sh path
#   scripts/rc_baseballbug.sh state --before "Freddie Freeman"   # a moment of 2024 WS Game 1 (scripts/ws_g1.py bug ...)
#   scripts/rc_baseballbug.sh update '{"AwayName": "NYY", ...}'  # all 16 UpdateBaseballBug parameters as JSON
#   scripts/rc_baseballbug.sh delayed on|off
#   scripts/rc_baseballbug.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCBaseballBug)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    [ $# -ge 2 ] || { echo "usage: $0 state --first-pitch|--before PLAYER|--after PLAYER [--inning N]|--final" >&2; exit 2; }
    rc_call "$OBJ" UpdateBaseballBug "$(python3 -I "$HERE/ws_g1.py" bug "${@:2}")" ;;
  update)
    [ $# -eq 2 ] || { echo "usage: $0 update JSON" >&2; exit 2; }
    rc_call "$OBJ" UpdateBaseballBug "$2" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,10p' "$0"; exit 2 ;;
esac
