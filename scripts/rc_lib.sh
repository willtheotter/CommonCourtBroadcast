#!/usr/bin/env bash
# Shared Remote Control helpers for the CC graphics scripts. Source it; don't run it.
# Talks to 127.0.0.1:30010 only, through /remote/object/call (allowlisted functions),
# /remote/object/property (read only) and /remote/object/describe.

RC="http://127.0.0.1:30010"
LEVEL_PREFIX="${LEVEL_PREFIX:-/Game/Main.Main:PersistentLevel}"
LOG="${LOG:-$HOME/Library/Logs/Unreal Engine/CommonCourtBroadcastEditor/CommonCourtBroadcast.log}"

# json <python expression over a = sys.argv[1:]> [args...]: builds JSON so quotes and non-ASCII are escaped.
json() { local expr="$1"; shift; python3 -I -c "import json,sys; a=sys.argv[1:]; print(json.dumps($expr))" "$@"; }

rc_up() {
  curl -sS -m 3 -o /dev/null "$RC/remote/info" 2>/dev/null \
    || { echo "Remote Control is not answering on 127.0.0.1:30010. Is Unreal open?" >&2; return 1; }
}

# find_actor <ActorNamePrefix>: prints the object path of the first placed actor that exists
# (<prefix>, <prefix>_0 … <prefix>_9 in level Main). OBJECT_PATH, if set, wins.
find_actor() {
  if [ -n "${OBJECT_PATH:-}" ]; then echo "$OBJECT_PATH"; return 0; fi
  local name path code
  for name in "$1" "$1"_{0..9}; do
    path="$LEVEL_PREFIX.$name"
    code="$(curl -sS -o /dev/null -w '%{http_code}' -X PUT "$RC/remote/object/describe" -H "Content-Type: application/json" \
      --data "$(json '{"ObjectPath": a[0]}' "$path")")"
    if [ "$code" = 200 ]; then echo "$path"; return 0; fi
  done
  echo "No $1 actor found in level Main. Place one (see docs) or set OBJECT_PATH." >&2
  return 1
}

# rc_call <object path> <function> <json parameters>: prints the body and "HTTP <code>".
rc_call() {
  curl -sS -w "\nHTTP %{http_code}\n" -X PUT "$RC/remote/object/call" -H "Content-Type: application/json" \
    --data "$(json '{"ObjectPath": a[0], "FunctionName": a[1], "Parameters": json.loads(a[2]), "GenerateTransaction": False}' "$1" "$2" "$3")"
}

# read_prop <object path> <property>: prints the value (strings bare, bools True/False, numbers as-is).
read_prop() {
  curl -sS -X PUT "$RC/remote/object/property" -H "Content-Type: application/json" \
    --data "$(json '{"ObjectPath": a[0], "PropertyName": a[1], "Access": "READ_ACCESS"}' "$1" "$2")" \
  | python3 -I -c 'import json,sys; v=list(json.load(sys.stdin).values())[0]; print(json.dumps(v) if isinstance(v,(dict,list)) else v)'
}

# ---------- test bookkeeping ----------

fails=0
step() { printf '\n[%s] %s\n' "$(date +%H:%M:%S)" "$*"; }
ok() { echo "  ok: $*"; }
bad() { echo "  FAIL: $*"; fails=$((fails + 1)); }

# check_call <object path> <function> <json>: runs rc_call and fails unless HTTP 200.
check_call() {
  local out; out="$(rc_call "$@" 2>&1)" || true
  if grep -q '^HTTP 200$' <<<"$out"; then ok "$2 $3"; else bad "$2 $3"; sed 's/^/    /' <<<"$out"; fi
}

# expect <object path> <property> <value>
expect() {
  local got; got="$(read_prop "$1" "$2" 2>/dev/null || echo '<read failed>')"
  if [ "$got" = "$3" ]; then ok "$2 = $3"; else bad "$2 = '$got', expected '$3'"; fi
}

log_mark() { log_start=0; [ -f "$LOG" ] && log_start=$(wc -l < "$LOG"); }
log_since() { [ -f "$LOG" ] && tail -n +"$((log_start + 1))" "$LOG" | grep -E "$1" || true; }

# expect_log <regex category> <fixed text> <description>
expect_log() {
  if [ ! -f "$LOG" ]; then echo "  (log not found; check the Output Log by hand for: $2)"; return; fi
  if log_since "$1" | grep -qF -- "$2"; then ok "log: $3"; else bad "log: $3 (not found: $2)"; fi
}

finish() {
  echo
  if [ "$fails" -eq 0 ]; then echo "PASS"; else echo "FAILED: $fails check(s)"; exit 1; fi
}
