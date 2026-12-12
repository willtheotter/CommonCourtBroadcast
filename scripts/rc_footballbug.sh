#!/usr/bin/env bash
# Remote Control helpers for the football score bug (ACCFootballBug). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/FOOTBALLBUG.md).
#
#   scripts/rc_footballbug.sh path
#   scripts/rc_footballbug.sh state --at 4:01:56      # a moment of Rams 54, Chiefs 51 (scripts/rams_chiefs.py bug ...)
#   scripts/rc_footballbug.sh update '{"AwayName": "KC", ...}'   # all 14 UpdateFootballBug parameters as JSON
#   scripts/rc_footballbug.sh delayed on|off
#   scripts/rc_footballbug.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCFootballBug)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    [ $# -ge 2 ] || { echo "usage: $0 state --kickoff|--at Q:MM:SS|--after Q:MM:SS|--goal-to-go|--final" >&2; exit 2; }
    rc_call "$OBJ" UpdateFootballBug "$(python3 -I "$HERE/rams_chiefs.py" bug "${@:2}")" ;;
  update)
    [ $# -eq 2 ] || { echo "usage: $0 update JSON" >&2; exit 2; }
    rc_call "$OBJ" UpdateFootballBug "$2" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,10p' "$0"; exit 2 ;;
esac
