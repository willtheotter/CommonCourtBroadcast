#!/usr/bin/env bash
# Pixel check of the text: puts five graphics on air with known values, renders one frame through ProgramCamera
# (UCCFrameCheck::CheckProgramText over Remote Control, 127.0.0.1 only) and checks that every string is drawn as
# letters: not a solid block (a font the text material can't sample) and not missing (a Runtime font), that the
# ticker's crawl, laid out letter by letter, has no letters overlapping their neighbours, and that the frame holds
# exactly those five graphics: nothing of an off-air graphic renders (the photo finish is loaded but off air), no
# two graphics overlap, no stray ink. Then it proves the off-air check fails on a graphic caught mid-TakeOut.
# The other tests read values, not pixels, so they can't see any of this. Ends PASS or FAILED.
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
TICK="$(find_actor CCTicker)" || exit 1
PHOTO="$(find_actor CCPhotoFinish)" || exit 1
ALL=("$BUG" "$LOWER" "$CARD" "$TOWER" "$TICK")
trap 'for g in "${ALL[@]}"; do rc_call "$g" TakeOut "{}" >/dev/null 2>&1 || true; done' EXIT

step "Font pages: the editor log has no distance-field warning"
if grep -q "isn't a distance-field page" "$LOG" 2>/dev/null; then
  bad "$(grep -m1 "isn't a distance-field page" "$LOG" | sed 's/.*LogCCGraphics: Warning: //')"
else
  ok "no font page warning"
fi

step "Score bug, lower third, stat card, leader tower and ticker on air with known values (the web app's demo game; Daytona lap 57)"
for g in "${ALL[@]}"; do check_call "$g" SetDataDelayed '{"bDelayed": false}'; done
check_call "$BUG" UpdateScoreBug "$(json 'dict(zip(["Home","HomeScore","Away","AwayScore","Clock","Status"], a))' SMT 72 HBR 71 "" "END 3RD")"
check_call "$LOWER" UpdateLowerThird "$(json 'dict(zip(["Headline","Subtitle","Tag","AccentColor"], a))' "Harbor at Summit" "END 3RD · Summit leads 72–71" LIVE "#B8432F")"
check_call "$CARD" UpdateStatCard "$(json 'dict(zip(["Title","AwayLabel","AwaySub","AwayColor","HomeLabel","HomeSub","HomeColor"], a[:7]), Stats=a[7:])' "BY QUARTER" HARBOR "" "#1B5E9E" SUMMIT "" "#B8432F" "1ST|24|22" "2ND|24|25" "3RD|23|25")"
check_call "$TOWER" UpdateLeaderTower "$(python3 -I "$HERE/daytona16.py" tower --lap 57)"
check_call "$TICK" UpdateTicker "$(json 'dict(Label="SCORES", Items=a)' "NBA|HBR 109|SMT 106|FINAL/OT" "NFL|RDG 27|BAY 23|FINAL" "MLS|EPT 2|LKS 2|FINAL")"
check_call "$PHOTO" UpdatePhotoFinish "$(python3 -I "$HERE/daytona16.py" finish)"
check_call "$PHOTO" TakeOut '{}'   # loaded with data, off air: nothing of it may render
for g in "${ALL[@]}"; do check_call "$g" TakeIn '{}'; done
sleep 2   # transitions done
TICK_LEFT=$(( 96 + $(read_prop "$TICK" LabelBlockWidth | cut -d. -f1) ))   # crawl window, canvas px

step "Render through ProgramCamera and measure every string"
EXPECT="$(for g in "${ALL[@]}"; do printf '%s,' "${g##*.}"; done)"
out="$(rc_call "$CHECK" CheckProgramText "$(json 'dict(ExpectOnAir=a[0], FrameName="program")' "${EXPECT%,}")")"
if ! grep -q '^HTTP 200$' <<<"$out"; then
  bad "CheckProgramText call failed (allowlist row in docs/FRAME.md):"; sed 's/^/    /' <<<"$out"
  finish
fi
report="$(sed '$d' <<<"$out" | TICK_LEFT="$TICK_LEFT" python3 -I -c '
import json, os, sys
lines = json.load(sys.stdin)["ReturnValue"]
head = lines[0].split("|")
if head[0] != "frame":
    print("FAIL " + lines[0]); sys.exit()
print("INFO frame " + head[1] + ", saved to " + head[2])
rows = [l.split("|") for l in lines[1:] if not l.startswith("@")]
judged = [r for r in rows if r[5] != "SMALL"]
# The ticker: letters fully inside the crawl window (not half under the label block or the end cap), in order
# along the row; the ink of a letter must not run 2 px or more into the ink of the next one.
left, right = int(os.environ["TICK_LEFT"]) + 1, 96 + 1728 - 40
tick = sorted(((int(r[2].split(",")[0]), int(r[2].split(",")[2]), [int(v) for v in r[6].split(",")])
               for r in rows if r[0].startswith("CCTicker") and r[1].startswith("Glyph") and r[6]
               and int(r[2].split(",")[0]) >= left and int(r[2].split(",")[0]) + int(r[2].split(",")[2]) <= right),
              key=lambda g: g[2][0])
pairs = [(a, b) for a, b in zip(tick, tick[1:]) if b[0] - (a[0] + a[1]) < 6]   # neighbours in a word, not across a space
worst = max((a[2][1] - b[2][0] for a, b in pairs), default=None)
bad = [(a, b) for a, b in pairs if a[2][1] - b[2][0] >= 2]
for a, b in bad[:5]:
    print(f"FAIL ticker letters overlap: ink {a[2][0]}-{a[2][1]} runs into ink {b[2][0]}-{b[2][1]}")
word = "OK" if len(pairs) >= 20 and not bad else "FAIL"
print(f"{word} ticker: {len(pairs)} neighbouring letter pairs, none overlapping (closest: {-worst if worst is not None else 0} px apart)" if not bad
      else f"{word} ticker: {len(bad)} of {len(pairs)} neighbouring letter pairs overlap")
for actor in sys.argv[1:]:
    name = actor.rsplit(".", 1)[-1]
    n = sum(r[0] == name and r[5] == "OK" for r in judged)
    word = "OK" if n else "FAIL"
    print(f"{word} {name}: {n} string(s) drawn as letters")
print("END")
' "${ALL[@]}")"
# A report cut short (a script error) must fail, not pass quietly.
grep -qx END <<<"$report" || bad "the frame report did not finish (script error above?)"
# Strings, the on-air set, off-air ink, overlaps, stray ink (scripts/frame_report.py, shared with check_frame.sh).
whole="$(sed '$d' <<<"$out" | CC_CLIP="${TICK##*.}:$((TICK_LEFT + 1)):$((96 + 1728 - 40))" python3 -I "$HERE/frame_report.py" || true)"
grep -qx END <<<"$whole" || bad "the whole-frame report did not finish"
report="$(printf '%s\n%s' "$whole" "$report")"
while IFS= read -r line; do
  case "$line" in
    OK*) ok "${line#OK }" ;;
    FAIL*) bad "${line#FAIL }" ;;
    INFO*) echo "  ${line#INFO }" ;;
  esac
done <<<"$report"

step "The check catches an off-air graphic: TAKE the lower third out and render at once (mid-animation)"
check_call "$LOWER" TakeOut '{}'
if caught="$("$HERE/check_frame.sh" program-takeout "${ALL[@]:0:1}" "${ALL[@]:2}")"; then
  bad "the frame passed with the lower third still animating out"; sed 's/^/  /' <<<"$caught"
elif grep -q "off air but rendering: ${LOWER##*.}" <<<"$caught"; then
  ok "failed as it should: $(grep -m1 "off air but rendering: ${LOWER##*.}" <<<"$caught" | sed 's/.*FAIL //')"
else
  bad "failed, but not on the lower third:"; sed 's/^/  /' <<<"$caught"
fi
sleep 1.5
if "$HERE/check_frame.sh" program-after "${ALL[@]:0:1}" "${ALL[@]:2}" >/dev/null; then
  ok "once its TakeOut is done, the same frame passes"
else
  bad "the frame still fails after the lower third's TakeOut finished:"; "$HERE/check_frame.sh" program-after "${ALL[@]:0:1}" "${ALL[@]:2}" | sed 's/^/  /' || true
fi

finish
