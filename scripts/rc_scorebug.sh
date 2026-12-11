#!/usr/bin/env bash
# Remote Control helpers for the C++ score bug. Talks to 127.0.0.1 only.
#
#   scripts/rc_scorebug.sh presets                     # list all presets
#   scripts/rc_scorebug.sh list                        # show the preset (preset mode)
#   scripts/rc_scorebug.sh describe                    # describe the actor (object mode)
#   scripts/rc_scorebug.sh update HOME 10 AWAY 8 "4:32" "2ND"
#   scripts/rc_scorebug.sh delayed on|off
#
# MODE=object (default): PUT /remote/object/call on OBJECT_PATH.
#   Needs ACCScoreBug's two functions in Project Settings > Remote Control >
#   Custom Allowed Remote Function Calls.
# MODE=preset: PUT /remote/preset/$PRESET/function/<label>.
set -euo pipefail

# Object path of the CCScoreBug actor in level Main (verify with: describe).
OBJECT_PATH="${OBJECT_PATH:-/Game/Main.Main:PersistentLevel.CCScoreBug_1}"

RC="http://127.0.0.1:30010"
MODE="${MODE:-object}"
PRESET="${PRESET:-CC_ScoreBug_Cpp}"
UPDATE_LABEL="${UPDATE_LABEL:-UpdateScoreBug}"
DELAY_LABEL="${DELAY_LABEL:-SetDataDelayed}"

# Build JSON with python so quotes and non-ASCII in values are escaped correctly.
need_object() { [ -n "$OBJECT_PATH" ] || { echo "Set OBJECT_PATH at the top of $0 (or in the environment)." >&2; exit 2; }; }

# Builds the request body with python so quotes and non-ASCII in values are escaped.
#   body <mode> <function> <json-encoded parameters>
body() {
  python3 -I - "$@" <<'PY'
import json, sys
mode, func, params, obj = sys.argv[1], sys.argv[2], json.loads(sys.argv[3]), sys.argv[4]
if mode == "object":
    out = {"ObjectPath": obj, "FunctionName": func, "Parameters": params, "GenerateTransaction": False}
else:
    out = {"Parameters": params, "GenerateTransaction": False}
print(json.dumps(out))
PY
}

# call <function> <preset label> <json-encoded parameters>
call() {
  local url
  if [ "$MODE" = "object" ]; then
    need_object; url="$RC/remote/object/call"
  else
    url="$RC/remote/preset/$PRESET/function/$2"
  fi
  curl -sS -w "\nHTTP %{http_code}\n" -X PUT "$url" \
    -H "Content-Type: application/json" --data "$(body "$MODE" "$1" "$3" "$OBJECT_PATH")"
}

case "${1:-}" in
  presets)
    curl -sS "$RC/remote/presets"; echo ;;
  list)
    curl -sS "$RC/remote/preset/$PRESET"; echo ;;
  describe)
    need_object
    curl -sS -w "\nHTTP %{http_code}\n" -X PUT "$RC/remote/object/describe" -H "Content-Type: application/json" \
      --data "$(python3 -I -c 'import json,sys; print(json.dumps({"ObjectPath": sys.argv[1]}))' "$OBJECT_PATH")" ;;
  update)
    [ $# -eq 7 ] || { echo "usage: $0 update HOME HOME_SCORE AWAY AWAY_SCORE CLOCK STATUS" >&2; exit 2; }
    params=$(python3 -I -c 'import json,sys; k=["Home","HomeScore","Away","AwayScore","Clock","Status"]; print(json.dumps(dict(zip(k, sys.argv[1:]))))' "${@:2}")
    call UpdateScoreBug "$UPDATE_LABEL" "$params" ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    call SetDataDelayed "$DELAY_LABEL" "{\"bDelayed\": $v}" ;;
  *)
    sed -n '2,13p' "$0"; exit 2 ;;
esac
