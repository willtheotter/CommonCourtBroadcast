#!/usr/bin/env bash
# Remote Control helpers for the C++ score bug (preset CC_ScoreBug_Cpp).
# Talks to 127.0.0.1 only.
#
#   scripts/rc_scorebug.sh presets                     # list all presets
#   scripts/rc_scorebug.sh list                        # show CC_ScoreBug_Cpp contents
#   scripts/rc_scorebug.sh update HOME 10 AWAY 8 "4:32" "2ND"
#   scripts/rc_scorebug.sh delayed on|off
set -euo pipefail

RC="http://127.0.0.1:30010"
PRESET="${PRESET:-CC_ScoreBug_Cpp}"
UPDATE_LABEL="${UPDATE_LABEL:-UpdateScoreBug}"
DELAY_LABEL="${DELAY_LABEL:-SetDataDelayed}"

# Build JSON with python so quotes and non-ASCII in values are escaped correctly.
update_body() {
  python3 -I - "$@" <<'PY'
import json, sys
h, hs, a, as_, c, s = sys.argv[1:7]
print(json.dumps({"Parameters": {"Home": h, "HomeScore": hs, "Away": a,
                                 "AwayScore": as_, "Clock": c, "Status": s},
                  "GenerateTransaction": False}))
PY
}

case "${1:-}" in
  presets)
    curl -sS "$RC/remote/presets"; echo ;;
  list)
    curl -sS "$RC/remote/preset/$PRESET"; echo ;;
  update)
    [ $# -eq 7 ] || { echo "usage: $0 update HOME HOME_SCORE AWAY AWAY_SCORE CLOCK STATUS" >&2; exit 2; }
    shift
    curl -sS -X PUT "$RC/remote/preset/$PRESET/function/$UPDATE_LABEL" \
      -H "Content-Type: application/json" --data "$(update_body "$@")"; echo ;;
  delayed)
    case "${2:-}" in on) v=true ;; off) v=false ;; *) echo "usage: $0 delayed on|off" >&2; exit 2 ;; esac
    curl -sS -X PUT "$RC/remote/preset/$PRESET/function/$DELAY_LABEL" \
      -H "Content-Type: application/json" \
      --data "{\"Parameters\":{\"bDelayed\":$v},\"GenerateTransaction\":false}"; echo ;;
  *)
    sed -n '2,8p' "$0"; exit 2 ;;
esac
