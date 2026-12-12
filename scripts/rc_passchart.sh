#!/usr/bin/env bash
# Remote Control helpers for the pass chart (ACCPassChart). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/PASSCHART.md).
#
#   scripts/rc_passchart.sh path
#   scripts/rc_passchart.sh state --qb mahomes --upto 3:07:15   # his attempts up to that play (Rams 54, Chiefs 51)
#   scripts/rc_passchart.sh state --qb goff --final             # all of them, totals from the ground truth
#   scripts/rc_passchart.sh delayed on|off
#   scripts/rc_passchart.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCPassChart)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    [ $# -ge 4 ] || { echo "usage: $0 state --qb mahomes|goff --upto Q:MM:SS|--final" >&2; exit 2; }
    rc_call "$OBJ" UpdatePassChart "$(python3 -I "$HERE/rams_chiefs.py" pass "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,9p' "$0"; exit 2 ;;
esac
