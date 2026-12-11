#!/usr/bin/env bash
# Cycles the C++ score bug through 5 game states, 3 seconds apart, via Remote Control
# (127.0.0.1 only), then reads the final values back and checks the editor log.
#
#   scripts/test_scorebug.sh            # object mode (default)
#   MODE=preset scripts/test_scorebug.sh
#   DELAY=5 scripts/test_scorebug.sh    # slower
#
# Unreal must be open with level Main loaded.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
RC_SH="$HERE/rc_scorebug.sh"
DELAY="${DELAY:-3}"
LOG="${LOG:-$HOME/Library/Logs/Unreal Engine/CommonCourtBroadcastEditor/CommonCourtBroadcast.log}"
# Same default as rc_scorebug.sh.
OBJECT_PATH="${OBJECT_PATH:-$(sed -n 's/^OBJECT_PATH="\${OBJECT_PATH:-\(.*\)}"$/\1/p' "$RC_SH")}"
export OBJECT_PATH

fails=0
step() { printf '\n[%s] %s\n' "$(date +%H:%M:%S)" "$*"; }

# rc <args...>: runs rc_scorebug.sh and fails the test unless it answered HTTP 200.
rc() {
  local out
  out="$("$RC_SH" "$@" 2>&1)" || true
  if grep -q '^HTTP 200$' <<<"$out"; then
    echo "  ok: $*"
  else
    echo "  FAIL: $*"; sed 's/^/    /' <<<"$out"; fails=$((fails + 1))
  fi
}

read_prop() {
  curl -sS -X PUT "http://127.0.0.1:30010/remote/object/property" -H "Content-Type: application/json" \
    --data "$(python3 -I -c 'import json,sys; print(json.dumps({"ObjectPath": sys.argv[1], "PropertyName": sys.argv[2], "Access": "READ_ACCESS"}))' "$OBJECT_PATH" "$1")" \
  | python3 -I -c 'import json,sys; print(list(json.load(sys.stdin).values())[0])'
}

expect() { # expect <property> <value>
  local got; got="$(read_prop "$1" 2>/dev/null || echo '<read failed>')"
  if [ "$got" = "$2" ]; then echo "  ok: $1 = $2"; else echo "  FAIL: $1 = '$got', expected '$2'"; fails=$((fails + 1)); fi
}

curl -sS -m 3 -o /dev/null http://127.0.0.1:30010/remote/presets \
  || { echo "Remote Control is not answering on 127.0.0.1:30010. Is Unreal open?" >&2; exit 1; }

log_start=0
[ -f "$LOG" ] && log_start=$(wc -l < "$LOG")
# Never leave the bug stuck on DATA DELAYED if the script is interrupted.
trap '"$RC_SH" delayed off >/dev/null 2>&1 || true' EXIT

step "1/5 Tip-off: HAWKS 0 - COMETS 0, 12:00, 1ST"
rc update HAWKS 0 COMETS 0 "12:00" 1ST
sleep "$DELAY"

step "2/5 Long home name THUNDERBIRD (11 chars): expect THUNDERBIR + warning in the log"
rc update THUNDERBIRD 18 COMETS 15 "7:05" 1ST
sleep "$DELAY"

step "3/5 Data delayed: status shows DATA DELAYED, everything else holds."
step "    An update sent now (HAWKS 30 - COMETS 28, 0:00, HALF) must NOT appear yet."
rc delayed on
rc update HAWKS 30 COMETS 28 "0:00" HALF
sleep "$DELAY"

step "4/5 Data restored: the held update appears (HAWKS 30 - COMETS 28, 0:00, HALF)"
rc delayed off
sleep "$DELAY"

step "5/5 Second half: HAWKS 42 - COMETS 39, 4:32, 2ND"
rc update HAWKS 42 COMETS 39 "4:32" 2ND

step "Read back final values"
expect HomeValue HAWKS
expect HomeScoreValue 42
expect AwayValue COMETS
expect AwayScoreValue 39
expect ClockValue "4:32"
expect StatusValue 2ND
expect bDataDelayed False

step "Editor log since the test started ($LOG)"
if [ -f "$LOG" ]; then
  new="$(tail -n +"$((log_start + 1))" "$LOG" | grep 'LogCCScoreBug' || true)"
  sed 's/^/  /' <<<"$new"
  if grep -q 'Home team name "THUNDERBIRD" is 11 characters; trimmed to "THUNDERBIR"' <<<"$new"; then
    echo "  ok: trim warning logged"
  else
    echo "  FAIL: trim warning not found"; fails=$((fails + 1))
  fi
else
  echo "  (log not found; check the Output Log by hand)"
fi

echo
if [ "$fails" -eq 0 ]; then echo "PASS"; else echo "FAILED: $fails check(s)"; exit 1; fi
