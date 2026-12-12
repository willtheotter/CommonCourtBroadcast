#!/usr/bin/env bash
# Remote Control helpers for the leader tower (ACCLeaderTower). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/LEADERTOWER.md).
#
#   scripts/rc_leadertower.sh path
#   scripts/rc_leadertower.sh state --lap 57            # 2016 Daytona 500: laps led through lap 57 (scripts/daytona16.py)
#   scripts/rc_leadertower.sh state --final --page 3    # ...the official finish, rows 31-40
#   scripts/rc_leadertower.sh delayed on|off
#   scripts/rc_leadertower.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCLeaderTower)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    rc_call "$OBJ" UpdateLeaderTower "$(python3 -I "$HERE/daytona16.py" tower "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,9p' "$0"; exit 2 ;;
esac
