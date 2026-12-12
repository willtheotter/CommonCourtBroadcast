#!/usr/bin/env bash
# Remote Control helpers for the C++ lower third (ACCLowerThird). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/LOWERTHIRD.md).
#
#   scripts/rc_lowerthird.sh path                                   # print the actor's object path
#   scripts/rc_lowerthird.sh update "HEADLINE" "Subtitle" "TAG" "#F2B705"   # tag/subtitle/colour may be ""
#   scripts/rc_lowerthird.sh delayed on|off
#   scripts/rc_lowerthird.sh take in|out
set -euo pipefail
. "$(cd "$(dirname "$0")" && pwd)/rc_lib.sh"

rc_up
OBJ="$(find_actor CCLowerThird)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  update)
    [ $# -eq 5 ] || { echo "usage: $0 update Headline Subtitle Tag AccentColor" >&2; exit 2; }
    rc_call "$OBJ" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,9p' "$0"; exit 2 ;;
esac
