#!/usr/bin/env bash
# Remote Control helpers for the C++ ticker (ACCTicker). Talks to 127.0.0.1 only.
# The functions must be on Custom Allowed Remote Function Calls (docs/TICKER.md).
#
#   scripts/rc_ticker.sh path
#   scripts/rc_ticker.sh update LABEL "LEAGUE|away|home|status" ...
#       e.g. update SCORES "NBA|HBR 58|SMT 61|3RD 6:44" "NFL|RDG 17|BAY 13|3RD 7:02" "MLS|EPT 1|LKS 1|HALF"
#   scripts/rc_ticker.sh delayed on|off
#   scripts/rc_ticker.sh take in|out
set -euo pipefail
. "$(cd "$(dirname "$0")" && pwd)/rc_lib.sh"

rc_up
OBJ="$(find_actor CCTicker)"

case "${1:-}" in
  path) echo "$OBJ" ;;
  update)
    [ $# -ge 3 ] || { echo "usage: $0 update LABEL ITEM..." >&2; exit 2; }
    rc_call "$OBJ" UpdateTicker "$(json 'dict(Label=a[0], Items=a[1:])' "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    rc_call "$OBJ" "$f" '{}' ;;
  *) sed -n '2,10p' "$0"; exit 2 ;;
esac
