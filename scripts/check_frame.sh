#!/usr/bin/env bash
# One checkpoint of the program output: renders a frame through ProgramCamera (UCCFrameCheck::CheckProgramText
# over Remote Control, 127.0.0.1 only), saves it to Saved/CCChecks/<name>.png, and fails if:
#   - the graphics on air aren't exactly the expected ones,
#   - any string is drawn as a block or not at all,
#   - any part of an off-air graphic renders, or there are lit pixels outside every on-air graphic,
#   - two graphics draw in the same place.
#
#   scripts/check_frame.sh <name> <expected on air...>     e.g. check_frame.sh kobe CCShotChart CCTicker
#   scripts/check_frame.sh clear none                      an empty frame
#
# Expected: actor names (CCScoreBug_1) or classes (CCScoreBug). Prints the findings; exits 1 on any failure.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

[ $# -ge 2 ] || { echo "usage: $0 <name> <expected on air...|none>" >&2; exit 2; }
name="$1"; shift
names=("${@##*.}")   # object paths work too: /Game/Main.Main:PersistentLevel.CCScoreBug_1 -> CCScoreBug_1
expect="$(IFS=,; echo "${names[*]}")"
out="$(rc_call "/Script/CommonCourtBroadcast.Default__CCFrameCheck" CheckProgramText \
  "$(json 'dict(ExpectOnAir=a[0], FrameName=a[1])' "$expect" "$name")" 2>&1)" || true
if ! grep -q '^HTTP 200$' <<<"$out"; then
  echo "  CHECK $name: CheckProgramText call failed (allowlist row in docs/GRAPHICS.md):"; sed 's/^/    /' <<<"$out"
  exit 1
fi
set +e
report="$(sed '$d' <<<"$out" | python3 -I "$HERE/frame_report.py")"
code=$?
set -e
grep -qx END <<<"$report" || { echo "  CHECK $name: the frame report did not finish"; exit 1; }
sed -e '/^END$/d' -e "s/^/  CHECK $name: /" <<<"$report"
exit "$code"
