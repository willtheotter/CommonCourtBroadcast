#!/usr/bin/env bash
# Remote Control helpers for the spray chart (ACCSprayChart). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/SPRAYCHART.md).
#
#   scripts/rc_spraychart.sh path
#   scripts/rc_spraychart.sh state --team LAD                          # 2024 WS Game 1 (scripts/ws_g1.py spray ...)
#   scripts/rc_spraychart.sh state --team LAD --batter "Freddie Freeman"
#   scripts/rc_spraychart.sh state --team both --through "Freddie Freeman" --inning 10
#   scripts/rc_spraychart.sh delayed on|off
#   scripts/rc_spraychart.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCSprayChart)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    rc_call "$OBJ" UpdateSprayChart "$(python3 -I "$HERE/ws_g1.py" spray "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,10p' "$0"; exit 2 ;;
esac
