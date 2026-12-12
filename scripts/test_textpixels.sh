#!/usr/bin/env bash
# Pixel check of the text: puts four graphics on air with known values, renders one frame through ProgramCamera
# (UCCFrameCheck::CheckProgramText over Remote Control, 127.0.0.1 only) and checks that every string is drawn as
# letters: not a solid block (a font the text material can't sample) and not missing (a Runtime font). The other
# tests read values, not pixels, so they can't see either. Ends PASS or FAILED.
#
#   scripts/test_textpixels.sh
#
# The frame is saved to Saved/CCChecks/program.png (open it to look). Unreal must be open with level Main, the
# camera ProgramCamera (docs/FRAME.md C) and the graphics placed. Everything is taken off air at the end.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
CHECK="/Script/CommonCourtBroadcast.Default__CCFrameCheck"
BUG="$(find_actor CCScoreBug_1 2>/dev/null || find_actor CCScoreBug)" || exit 1
LOWER="$(find_actor CCLowerThird)" || exit 1
CARD="$(find_actor CCStatCard)" || exit 1
TOWER="$(find_actor CCLeaderTower)" || exit 1
ALL=("$BUG" "$LOWER" "$CARD" "$TOWER")
trap 'for g in "${ALL[@]}"; do rc_call "$g" TakeOut "{}" >/dev/null 2>&1 || true; done' EXIT

step "Font pages: the editor log has no distance-field warning"
if grep -q "isn't a distance-field page" "$LOG" 2>/dev/null; then
  bad "$(grep -m1 "isn't a distance-field page" "$LOG" | sed 's/.*LogCCGraphics: Warning: //')"
else
  ok "no font page warning"
fi

step "Score bug, lower third, stat card and leader tower on air with known values (the web app's demo game; Daytona lap 57)"
for g in "${ALL[@]}"; do check_call "$g" SetDataDelayed '{"bDelayed": false}'; done
check_call "$BUG" UpdateScoreBug "$(json 'dict(zip(["Home","HomeScore","Away","AwayScore","Clock","Status"], a))' SMT 72 HBR 71 "" "END 3RD")"
check_call "$LOWER" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "Harbor at Summit" "END 3RD · Summit leads 72–71" LIVE "#B8432F")"
check_call "$CARD" UpdateStatCard "$(json 'dict(zip(["Title","AwayLabel","AwaySub","AwayColor","HomeLabel","HomeSub","HomeColor"], a[:7]), Stats=a[7:])' "BY QUARTER" HARBOR "" "#1B5E9E" SUMMIT "" "#B8432F" "1ST|24|22" "2ND|24|25" "3RD|23|25")"
check_call "$TOWER" UpdateLeaderTower "$(python3 -I "$HERE/daytona16.py" tower --lap 57)"
for g in "${ALL[@]}"; do check_call "$g" TakeIn '{}'; done
sleep 2   # transitions done

step "Render through ProgramCamera and measure every string"
out="$(rc_call "$CHECK" CheckProgramText '{}')"
if ! grep -q '^HTTP 200$' <<<"$out"; then
  bad "CheckProgramText call failed (allowlist row in docs/FRAME.md):"; sed 's/^/    /' <<<"$out"
  finish
fi
report="$(sed '$d' <<<"$out" | python3 -I -c '
import json, sys
lines = json.load(sys.stdin)["ReturnValue"]
head = lines[0].split("|")
if head[0] != "frame":
    print("FAIL " + lines[0]); sys.exit()
print("INFO frame " + head[1] + ", saved to " + head[2])
rows = [l.split("|") for l in lines[1:]]
judged = [r for r in rows if r[5] != "SMALL"]
for r in rows:
    if r[5] not in ("OK", "SMALL"):
        print(f"FAIL {r[0]}.{r[1]} at {r[2]}: {r[5]} (ink {r[3]}, switches {r[4]})")
ok = sum(r[5] == "OK" for r in judged)
word = "OK" if judged and ok == len(judged) else "FAIL"
print(f"{word} {ok} of {len(judged)} strings drawn as letters ({len(rows) - len(judged)} too small to judge)")
for actor in sys.argv[1:]:
    name = actor.rsplit(".", 1)[-1]
    n = sum(r[0] == name and r[5] == "OK" for r in judged)
    word = "OK" if n else "FAIL"
    print(f"{word} {name}: {n} string(s) drawn as letters")
' "${ALL[@]}")"
while IFS= read -r line; do
  case "$line" in
    OK*) ok "${line#OK }" ;;
    FAIL*) bad "${line#FAIL }" ;;
    INFO*) echo "  ${line#INFO }" ;;
  esac
done <<<"$report"

finish
