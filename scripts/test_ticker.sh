#!/usr/bin/env bash
# Cycles the C++ ticker through 11 states, DELAY seconds apart, via Remote Control (127.0.0.1 only),
# reading values back after each and checking the editor log. Ends PASS or FAILED.
# Games are the common-court web app's own fictional demo games (Harbor at Summit, Ridgeview at Bayport,
# Eastport at Lakeside), in the item format its tests check ("NBA|HBR 58|SMT 61|3RD 6:44"). Lines marked
# "test text" are made up to hit a limit.
#
#   scripts/test_ticker.sh
#   DELAY=5 scripts/test_ticker.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Ticker placed (docs/TICKER.md). Keep the editor in
# front: in the background Unreal slows its frame rate and the crawl slows with it (step 2 would fail).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCTicker)" || exit 1
echo "Ticker: $OBJ"

# up LABEL ITEM...
up() { check_call "$OBJ" UpdateTicker "$(json 'dict(Label=a[0], Items=a[1:])' "$@")"; }
num() { read_prop "$OBJ" "$1"; }
# verify <description> <python expression over v (dict of the named properties)> PROP...
verify() {
  local what="$1" expr="$2"; shift 2
  local args=() p
  for p in "$@"; do args+=("$p" "$(num "$p")"); done
  local out
  if out="$(python3 -I -c "import sys; a=sys.argv[1:]; v={a[i]: float(a[i+1]) for i in range(0, len(a), 2)}; print(', '.join(f'{k}={x:g}' for k, x in v.items())); sys.exit(0 if ($expr) else 1)" "${args[@]}")"; then
    ok "$what ($out)"
  else
    bad "$what ($out)"
  fi
}

BOARD1=("NBA|HBR 58|SMT 61|3RD 6:44" "NFL|RDG 17|BAY 13|3RD 7:02" "MLS|EPT 1|LKS 1|HALF")
BOARD2=("NBA|HBR 66|SMT 70|3RD 2:10" "NFL|RDG 17|BAY 20|3RD 1:15" "MLS|EPT 1|LKS 1|HALF")
FINALS=("NBA|HBR 109|SMT 106|FINAL/OT" "NFL|RDG 27|BAY 23|FINAL" "MLS|EPT 2|LKS 2|FINAL")

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true; rc_call "$OBJ" TakeIn "{}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/11 CLEAR, PREVIEW off air (3 games, live first), then TAKE: slides up, crawl moves left"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
up SCORES "${BOARD1[@]}"
expect "$OBJ" ShownLabel SCORES
expect "$OBJ" ShownItems "$(json 'a' "${BOARD1[@]}")"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
verify "letters on screen" 'v["VisibleGlyphs"] > 20' VisibleGlyphs
sleep "$DELAY"

step "2/11 Crawl speed: 2 s apart, it moves about 220 px (110 px/s)"
a="$(num CrawlOffset)"; t0="$(python3 -I -c 'import time; print(time.monotonic())')"
sleep 2
b="$(num CrawlOffset)"; t1="$(python3 -I -c 'import time; print(time.monotonic())')"
w="$(num LoopWidth)"
if out="$(python3 -I -c 'import sys; a,b,w,t0,t1=map(float,sys.argv[1:]); d=(b-a)%w; s=d/(t1-t0); print(f"{d:.0f} px in {t1-t0:.2f} s = {s:.0f} px/s, loop {w:.0f} px"); sys.exit(0 if 85<=s<=135 else 1)' "$a" "$b" "$w" "$t0" "$t1")"; then
  ok "crawl speed: $out"
else
  bad "crawl speed: $out (expected 110 px/s; is the editor in the background?)"
fi
sleep "$DELAY"

step "3/11 Scores change (HBR 66-70, BAY 20): the crawl keeps its place, no jump back to the start"
before="$(num CrawlOffset)"; t0="$(python3 -I -c 'import time; print(time.monotonic())')"
up SCORES "${BOARD2[@]}"
after="$(num CrawlOffset)"; t1="$(python3 -I -c 'import time; print(time.monotonic())')"
w="$(num LoopWidth)"
if out="$(python3 -I -c 'import sys; a,b,w,t0,t1=map(float,sys.argv[1:]); d=(b-a)%w; print(f"{a:.0f} -> {b:.0f} px over {t1-t0:.2f} s"); sys.exit(0 if d <= 110*(t1-t0)+40 else 1)' "$before" "$after" "$w" "$t0" "$t1")"; then
  ok "position kept: $out"
else
  bad "position jumped: $out"
fi
expect "$OBJ" ShownItems "$(json 'a' "${BOARD2[@]}")"
sleep "$DELAY"

step "4/11 Clean edges: nothing drawn left of the ticker or past its right edge"
for i in 1 2 3; do
  verify "edges, sample $i" 'v["CrawlMinX"] >= 0 and v["CrawlMaxX"] <= 1728 and v["GlyphsDropped"] == 0' CrawlMinX CrawlMaxX GlyphsDropped
  sleep 0.4
done
sleep "$DELAY"

step "5/11 Long label (test text, 17 chars): trimmed to 10 with a warning; label block widens"
up "AROUND THE LEAGUE" "${BOARD2[@]}"
expect "$OBJ" ShownLabel "AROUND THE"
verify "label block fits the label" 'v["LabelBlockWidth"] > 150' LabelBlockWidth
sleep "$DELAY"

step "6/11 Bad items (test text): one not 4 parts, one with no home team, one over 40 chars: dropped"
up SCORES "NBA|HBR 66|SMT 70" "${BOARD2[0]}" "NFL|RDG 17||3RD 1:15" "${BOARD2[1]}" "NBA|HARBOR 66|SUMMIT 70|3RD 2:10 TIMEOUT SUMMIT" "${BOARD2[2]}"
expect "$OBJ" ShownItems "$(json 'a' "${BOARD2[@]}")"
expect "$OBJ" ShownLabel SCORES
sleep "$DELAY"

step "7/11 45 items (the three games repeated, test text): first 40 crawl, warning for 5"
many=(); for i in $(seq 1 15); do many+=("${BOARD2[@]}"); done
up SCORES "${many[@]}"
verify "40 items, all letters drawn" 'v["GlyphsDropped"] == 0' GlyphsDropped
expect "$OBJ" ShownItems "$(json 'a[:40]' "${many[@]}")"
sleep "$DELAY"

step "8/11 Refused: empty label, then only unusable items: the 40 items stay"
up "  " "${BOARD1[@]}"
up SCORES "NBA|HBR" "nonsense"
expect "$OBJ" ShownLabel SCORES
expect "$OBJ" ShownItems "$(json 'a[:40]' "${many[@]}")"
up SCORES "${BOARD2[@]}"
sleep "$DELAY"

step "9/11 DATA DELAYED: caption under the label, statuses dimmed; finals sent now must NOT show"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
up SCORES "${FINALS[@]}"
expect "$OBJ" bDataDelayed True
expect "$OBJ" ItemsValue "$(json 'a' "${FINALS[@]}")"
expect "$OBJ" ShownItems "$(json 'a' "${BOARD2[@]}")"
sleep "$DELAY"

step "10/11 Data restored: finals appear (FINAL/OT), crawl still in place"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" bDataDelayed False
expect "$OBJ" ShownItems "$(json 'a' "${FINALS[@]}")"
sleep "$DELAY"

step "11/11 CLEAR then TAKE (slides down, then up; crawl picks up again)"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
a="$(num CrawlOffset)"; sleep 0.5; b="$(num CrawlOffset)"
if [ "$a" != "$b" ]; then ok "crawl moving ($a -> $b)"; else bad "crawl not moving after TAKE ($a)"; fi

step "Editor log since the test started"
log_since 'LogCCTicker|LogCCGraphics: .*CCTicker' | sed 's/^/  /'
expect_log LogCCTicker 'Label "AROUND THE LEAGUE" is 17 characters; trimmed to "AROUND THE"' "label trim warning"
expect_log LogCCTicker 'Item 1 "NBA|HBR 66|SMT 70" is not LEAGUE|away|home|status' "3-part item dropped"
expect_log LogCCTicker 'Item 3 "NFL|RDG 17||3RD 1:15" has an empty league or team' "empty team dropped"
expect_log LogCCTicker 'Item 5 "NBA|HARBOR 66|SUMMIT 70|3RD 2:10 TIMEOUT SUMMIT" is 47 characters, over 40' "long item dropped"
expect_log LogCCTicker '5 more item(s) sent than fit; only the first 40 crawl.' "item limit warning"
expect_log LogCCTicker 'UpdateTicker refused: Label is empty' "empty label refused"
expect_log LogCCTicker 'UpdateTicker refused: none of the 2 item(s) is usable' "no usable items refused"
expect_log LogCCTicker 'UpdateTicker received while data is delayed' "update held while delayed"

finish
