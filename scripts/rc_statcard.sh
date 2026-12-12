#!/usr/bin/env bash
# Remote Control helpers for the C++ stat card (ACCStatCard). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/STATCARD.md).
#
#   scripts/rc_statcard.sh path
#   scripts/rc_statcard.sh update TITLE AWAY AWAYSUB AWAYCOLOR HOME HOMESUB HOMECOLOR "LABEL|away|home" ...
#       e.g. update "FIRST HALF" HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "FG %|48.9|44.2" "REB|22|19" "TO|6|9"
#   scripts/rc_statcard.sh delayed on|off
#   scripts/rc_statcard.sh take in|out
set -euo pipefail
. "$(cd "$(dirname "$0")" && pwd)/rc_lib.sh"

rc_up
OBJ="$(find_actor CCStatCard)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  update)
    [ $# -ge 9 ] || { echo "usage: $0 update Title AwayLabel AwaySub AwayColor HomeLabel HomeSub HomeColor STAT..." >&2; exit 2; }
    rc_call "$OBJ" UpdateStatCard "$(json 'dict(zip(["Title","AwayLabel","AwaySub","AwayColor","HomeLabel","HomeSub","HomeColor"], a[:7]), Stats=a[7:])' "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,10p' "$0"; exit 2 ;;
esac
