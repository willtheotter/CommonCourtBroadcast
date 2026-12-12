#!/usr/bin/env bash
# Remote Control helpers for the pitch sequence card (ACCPitchSequence). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/PITCHSEQUENCE.md).
#
#   scripts/rc_pitchsequence.sh path
#   scripts/rc_pitchsequence.sh state --at "Freddie Freeman" --inning 10           # 2024 WS Game 1 (scripts/ws_g1.py pitches ...)
#   scripts/rc_pitchsequence.sh state --at "Teoscar Hernandez" --inning 7 --pitch 4 # the first 4 pitches only
#   scripts/rc_pitchsequence.sh delayed on|off
#   scripts/rc_pitchsequence.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCPitchSequence)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    rc_call "$OBJ" UpdatePitchSequence "$(python3 -I "$HERE/ws_g1.py" pitches "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,9p' "$0"; exit 2 ;;
esac
