#!/usr/bin/env bash
# Remote Control helpers for the C++ score bug. Talks to 127.0.0.1 only.
# Uses PUT /remote/object/call on OBJECT_PATH. The functions must be listed in
# Project Settings > Remote Control > Custom Allowed Remote Function Calls
# (see Config/DefaultRemoteControl.ini and docs/GRAPHICS.md).
#
#   scripts/rc_scorebug.sh describe                    # check OBJECT_PATH resolves to the actor
#   scripts/rc_scorebug.sh update HAWKS 42 COMETS 39 "4:32" 2ND
#   scripts/rc_scorebug.sh delayed on|off
#   scripts/rc_scorebug.sh take in|out                 # TakeIn / TakeOut (animated)
set -euo pipefail

# Object path of the CCScoreBug actor in level Main (verify with: describe).
OBJECT_PATH="${OBJECT_PATH:-/Game/Main.Main:PersistentLevel.CCScoreBug_1}"

RC="http://127.0.0.1:30010"

# json <python expression over sys.argv[1:]>: builds request bodies so quotes and non-ASCII are escaped.
json() { local expr="$1"; shift; python3 -I -c "import json,sys; a=sys.argv[1:]; print(json.dumps($expr))" "$@"; }

# call <function> <json-encoded parameters>
call() {
  curl -sS -w "\nHTTP %{http_code}\n" -X PUT "$RC/remote/object/call" -H "Content-Type: application/json" \
    --data "$(json '{"ObjectPath": a[0], "FunctionName": a[1], "Parameters": json.loads(a[2]), "GenerateTransaction": False}' "$OBJECT_PATH" "$1" "$2")"
}

case "${1:-}" in
  describe)
    curl -sS -w "\nHTTP %{http_code}\n" -X PUT "$RC/remote/object/describe" -H "Content-Type: application/json" \
      --data "$(json '{"ObjectPath": a[0]}' "$OBJECT_PATH")" ;;
  update)
    [ $# -eq 7 ] || { echo "usage: $0 update Home HomeScore Away AwayScore Clock Status" >&2; exit 2; }
    call UpdateScoreBug "$(json 'dict(zip(["Home","HomeScore","Away","AwayScore","Clock","Status"], a))' "${@:2}")" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    call SetDataDelayed "{\"bDelayed\": $v}" ;;
  take)
    case "${2:-}" in in) f=TakeIn ;; out) f=TakeOut ;; *) echo "usage: $0 take in|out" >&2; exit 2 ;; esac
    call "$f" '{}' ;;
  *)
    sed -n '2,10p' "$0"; exit 2 ;;
esac
