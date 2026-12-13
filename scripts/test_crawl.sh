#!/usr/bin/env bash
# Tests the ticker's crawl mode (UpdateCrawl: "TAG|text" items and a credit line, e.g. ON THIS DAY news) in 9 steps,
# DELAY seconds apart, via Remote Control (127.0.0.1 only), reading values back and checking the editor log.
# Ends PASS or FAILED. Every item and credit here is made-up TEST TEXT (it says so on screen); the real
# ON THIS DAY items are in data/on_this_day.json.
#
#   scripts/test_crawl.sh
#   DELAY=5 scripts/test_crawl.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Ticker placed (docs/TICKER.md). Keep the editor in front.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCTicker)" || exit 1
echo "Ticker: $OBJ"

# crawl LABEL CREDIT ITEM...
crawl() { check_call "$OBJ" UpdateCrawl "$(json 'dict(Label=a[0], Credit=a[1], Items=a[2:])' "$@")"; }
num() { read_prop "$OBJ" "$1"; }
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

CREDIT="TEST TEXT: CREDIT LINE"
SET1=("WORLD|TEST TEXT: FIRST ITEM" "SCIENCE|TEST TEXT: SECOND ITEM" "SPORTS|TEST TEXT: THIRD ITEM")
SET2=("NEWS|TEST TEXT: HELD ITEM ONE" "NEWS|TEST TEXT: HELD ITEM TWO")
# 90 characters of text each (the limit), so the window is as full of letters as the crawl gets.
LONG90="TEST TEXT: NINETY CHARACTERS OF CRAWL TEXT TO FILL THE WINDOW WITH LETTERS FROM END TO END"
LONG=("POLITICS|$LONG90" "BUSINESS|$LONG90" "CULTURE|$LONG90")
LABEL="ON THIS DAY · TEST DATE"
SCORES=("NBA|HBR 109|SMT 106|FINAL/OT" "NFL|RDG 27|BAY 23|FINAL")

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/9 CLEAR (every graphic, so the frame check sees only the ticker), crawl of 3 test items with a credit, TAKE"
for c in CCScoreBug CCLowerThird CCStatCard CCShotChart CCFootballBug CCQBDuel CCPassChart CCBaseballBug CCPitchSequence CCSprayChart CCLeaderTower CCPhotoFinish; do
  o="$(find_actor "$c")" && rc_call "$o" TakeOut '{}' >/dev/null
done
check_call "$OBJ" TakeOut '{}'
sleep 1
crawl "$LABEL" "$CREDIT" "${SET1[@]}"
expect "$OBJ" ShownLabel "$LABEL"
expect "$OBJ" bShownCrawl True
expect "$OBJ" ShownItems "$(json 'a' "${SET1[@]}")"
expect "$OBJ" ShownCredit "$CREDIT"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
verify "letters on screen" 'v["VisibleGlyphs"] > 20' VisibleGlyphs
a="$(num CrawlOffset)"; sleep 0.5; b="$(num CrawlOffset)"
if [ "$a" != "$b" ]; then ok "crawl moving ($a -> $b)"; else bad "crawl not moving ($a)"; fi
sleep "$DELAY"

step "2/9 Long label (test text, 32 chars): trimmed to 28 with a warning"
crawl "ON THIS DAY · TEST DATE 12345678" "$CREDIT" "${SET1[@]}"
expect "$OBJ" ShownLabel "ON THIS DAY · TEST DATE 1234"
crawl "$LABEL" "$CREDIT" "${SET1[@]}"
sleep "$DELAY"

step "3/9 Bad items (test text): no bar, a 13-character tag, a second bar, 91 characters of text: dropped"
crawl "$LABEL" "$CREDIT" "TEST TEXT NO BAR" "${SET1[0]}" "TOOLONGTAG123|TEST TEXT: LONG TAG" "${SET1[1]}" "NEWS|TEST|TEXT" "NEWS|${LONG90}X" "${SET1[2]}"
expect "$OBJ" ShownItems "$(json 'a' "${SET1[@]}")"
sleep "$DELAY"

step "4/9 Eight items (test text): the first 6 crawl, warning for 2"
eight=(); for y in 1 2 3 4 5 6 7 8; do eight+=("TAG$y|TEST TEXT: ITEM $y"); done
crawl "$LABEL" "$CREDIT" "${eight[@]}"
expect "$OBJ" ShownItems "$(json 'a[:6]' "${eight[@]}")"
sleep "$DELAY"

step "5/9 Refused: empty label, empty credit, a 91-character credit, only unusable items: the 6 items stay"
crawl "  " "$CREDIT" "${SET1[@]}"
crawl "$LABEL" "  " "${SET1[@]}"
crawl "$LABEL" "$LONG90." "${SET1[@]}"
crawl "$LABEL" "$CREDIT" "nonsense" "|x"
expect "$OBJ" ShownItems "$(json 'a[:6]' "${eight[@]}")"
expect "$OBJ" ShownCredit "$CREDIT"
sleep "$DELAY"

step "6/9 Three 90-character items: clean edges, every letter drawn (pool of 256)"
crawl "$LABEL" "$CREDIT" "${LONG[@]}"
for i in 1 2 3 4 5; do
  verify "edges, sample $i" 'v["CrawlMinX"] >= 0 and v["CrawlMaxX"] <= 1728 and v["GlyphsDropped"] == 0' CrawlMinX CrawlMaxX GlyphsDropped VisibleGlyphs
  sleep 0.7
done
crawl "$LABEL" "$CREDIT" "${SET1[@]}"
sleep 1.5
if bash "$HERE/check_frame.sh" crawl CCTicker; then ok "frame check with the crawl on air"; else bad "frame check with the crawl on air"; fi
sleep "$DELAY"

step "7/9 DATA DELAYED: a new crawl sent now is held; restored, it shows"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
crawl "$LABEL" "$CREDIT" "${SET2[@]}"
expect "$OBJ" ShownItems "$(json 'a' "${SET1[@]}")"
expect "$OBJ" ItemsValue "$(json 'a' "${SET2[@]}")"
sleep "$DELAY"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownItems "$(json 'a' "${SET2[@]}")"
sleep "$DELAY"

step "8/9 UpdateTicker switches back to scores: no credit, label SCORES"
check_call "$OBJ" UpdateTicker "$(json 'dict(Label="SCORES", Items=a)' "${SCORES[@]}")"
expect "$OBJ" bShownCrawl False
expect "$OBJ" ShownCredit ""
expect "$OBJ" ShownItems "$(json 'a' "${SCORES[@]}")"
sleep "$DELAY"

step "9/9 CLEAR"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False

step "Editor log since the test started"
log_since 'LogCCTicker' | sed 's/^/  /'
expect_log LogCCTicker 'Label "ON THIS DAY · TEST DATE 12345678" is 32 characters; trimmed to "ON THIS DAY · TEST DATE 1234" (MaxCrawlLabelLength = 28)' "label trim warning"
expect_log LogCCTicker 'Crawl item 1 "TEST TEXT NO BAR" is not TAG|text' "no-bar item dropped"
expect_log LogCCTicker 'Crawl item 3 "TOOLONGTAG123|TEST TEXT: LONG TAG" has a 13-character tag, over 10' "long tag dropped"
expect_log LogCCTicker 'Crawl item 5 "NEWS|TEST|TEXT" is not TAG|text' "second bar dropped"
expect_log LogCCTicker 'has 91 characters of text, over 90' "long item dropped"
expect_log LogCCTicker '2 more crawl item(s) sent than fit; only the first 6 crawl.' "item limit warning"
expect_log LogCCTicker 'UpdateCrawl refused: Label is empty' "empty label refused"
expect_log LogCCTicker 'UpdateCrawl refused: Credit is empty' "empty credit refused"
expect_log LogCCTicker 'UpdateCrawl refused: Credit is 91 characters, over 90' "long credit refused"
expect_log LogCCTicker 'UpdateCrawl refused: none of the 2 item(s) is usable' "no usable items refused"
expect_log LogCCTicker 'UpdateCrawl received while data is delayed' "update held while delayed"

finish
