#!/usr/bin/env bash
# Remote Control helpers for the photo finish card (ACCPhotoFinish). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/PHOTOFINISH.md).
#
#   scripts/rc_photofinish.sh path
#   scripts/rc_photofinish.sh state                 # 2016 Daytona 500: the top 4 (scripts/daytona16.py finish)
#   scripts/rc_photofinish.sh state --top 2         # ...only the top 2
#   scripts/rc_photofinish.sh delayed on|off
#   scripts/rc_photofinish.sh take in|out
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up
OBJ="$(find_actor CCPhotoFinish)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  state)
    rc_call "$OBJ" UpdatePhotoFinish "$(python3 -I "$HERE/daytona16.py" finish "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,8p' "$0"; exit 2 ;;
esac
