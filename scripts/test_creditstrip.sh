#!/usr/bin/env bash
# The credit strip above the ticker (CC Credit Strip, spawned at runtime): one strip lists every credit of what is
# on screen, in caps at 24 px, Retrosheet's notice in full on its own first line; it grows up from the ticker (one
# to three lines) and never reaches the lower third; it goes off under a slate and when nothing with a credit is on
# air; SetCredit refusals. Ends PASS or FAILED. Talks to 127.0.0.1:30010 only.
#
#   scripts/test_creditstrip.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"

rc_up || exit 1
for c in CCLowerThird CCStatCard CCBaseballBug CCLeftPanel CCTicker CCSlate CCCameraRig; do p="$(find_actor "$c")" || exit 1; eval "OBJ_$c=\"\$p\""; done
o() { eval "echo \"\$OBJ_$1\""; }
py() { python3 -I "$HERE/$1" "${@:2}"; }
up() { check_call "$(o "$1")" "$2" "$3"; }
clear_all() { bash "$HERE/clear_all.sh" creditstrip-clear >/dev/null || bad "CLEAR"; }
upper() { python3 -I -c 'import sys; print(sys.argv[1].upper())' "$1"; }
frame() {
  local out
  if out="$(bash "$HERE/check_frame.sh" "creditstrip-$1" "${@:2}" 2>&1)"; then ok "$1: frame check passed ($(grep -o 'credit strip .*' <<<"$out" | head -1))"; else echo "$out"; bad "$1: frame check"; fi
}
trap clear_all EXIT
clear_all
NOTICE="$(py credits.py ws | awk -F'\t' '$1=="CCBaseballBug"{print $2}' | python3 -I -c 'import json,sys; print(json.load(sys.stdin)["Credit"])')"

step "1/6 Every segment's credits fit the strip at 24 px (scripts/credits.py check)"
if out="$(py credits.py check)"; then ok "$(tail -1 <<<"$out")"; else echo "$out"; bad "credits.py check"; fi

step "2/6 One credit: a lower third with SetCredit; the strip comes on with it, one line, bottom at 960"
up CCLowerThird SetCredit '{"Credit": "Race data: Wikipedia, \"2016 Daytona 500\", CC BY-SA 4.0"}'
expect "$(o CCLowerThird)" DataCredit 'Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0'
up CCLowerThird UpdateLowerThird '{"Headline": "DENNY HAMLIN", "Subtitle": "WINS BY 0.010 SECONDS", "Tag": "", "AccentColor": ""}'
up CCLowerThird TakeIn '{}'
sleep 1.4
STRIP="$(find_actor CCCreditStrip)"
expect "$STRIP" bOnAir True
expect "$STRIP" ShownCredits 'RACE DATA: WIKIPEDIA, "2016 DAYTONA 500", CC BY-SA 4.0'
expect "$STRIP" CanvasRect "96,920,1728,40"
expect "$(o CCLowerThird)" CanvasRect "96,740,1100,120"
frame one CCLowerThird

step "3/6 Retrosheet: the notice in full on the first line, other credits after it, repeats listed once"
up CCBaseballBug SetCredit "$(json '{"Credit": a[0]}' "$NOTICE")"
up CCBaseballBug UpdateBaseballBug "$(python3 -I -c 'import json,sys; sys.path.insert(0, sys.argv[1]); import ws_g1 as w; t = w.load(); print(json.dumps(w.bug_after(t, len(t["plays"]) - 1)))' "$HERE")"
up CCLeftPanel UpdateLeftPanel "$(py left_panel.py ws)"
up CCLowerThird SetCredit "$(json '{"Credit": a[0] + "\n" + a[1]}' "$NOTICE" 'Wikipedia, "2024 World Series", CC BY-SA 4.0')"
for c in CCBaseballBug CCLeftPanel; do up "$c" TakeIn '{}'; done
sleep 1.4
lines="$(read_prop "$STRIP" ShownLines)"
first="$(python3 -I -c 'import json,sys; print(json.loads(sys.argv[1])[0])' "$lines" 2>/dev/null || echo "$lines")"
[ "$first" = "$(upper "$NOTICE")" ] && ok "line 1 is the notice, in full" || bad "line 1: $first"
n="$(python3 -I -c 'import sys; s=sys.argv[1]; print(s.count(sys.argv[2]))' "$(read_prop "$STRIP" ShownCredits)" "INTERESTED PARTIES")"
[ "$n" = 1 ] && ok "the notice is listed once (bug, panel and lower third all carry it)" || bad "the notice is listed $n times"
expect "$STRIP" CanvasRect "96,894,1728,66"
expect "$STRIP" Overflow ""
frame retrosheet CCLowerThird CCBaseballBug CCLeftPanel

step "4/6 Three lines with the ticker's crawl credit and a photo; still clear of the lower third"
up CCCameraRig SetBackground "$(py backgrounds.py args ws)"
up CCTicker UpdateCrawl "$(py on_this_day.py 10-25)"
up CCBaseballBug SetCredit "$(json '{"Credit": a[0] + "\n" + a[1]}' "$NOTICE" 'Wikipedia, "2025 National League Championship Series", CC BY-SA 4.0; Wikipedia, "Shohei Ohtani", CC BY-SA 4.0')"
up CCTicker TakeIn '{}'
sleep 1.8
expect "$STRIP" Overflow ""
expect "$STRIP" CanvasRect "96,868,1728,92"
frame three CCLowerThird CCBaseballBug CCLeftPanel CCTicker

step "5/6 Under a slate the strip goes off; it comes back after; CLEAR takes it off"
for c in CCLowerThird CCBaseballBug CCLeftPanel CCTicker; do up "$c" TakeOut '{}'; done
sleep 1.4
expect "$STRIP" ShownCredits "$(upper "$(py backgrounds.py credit ws)")"   # the photo alone still has its credit
up CCSlate UpdateSlate "$(py slates.py open ws --photos)"
up CCSlate TakeIn '{}'
sleep 1.4
expect "$STRIP" bOnAir False
up CCSlate TakeOut '{}'
sleep 1.4
expect "$STRIP" bOnAir True
clear_all
sleep 2.0
expect "$STRIP" bOnAir False

step "6/6 SetCredit refusals: a credit over 200 characters, four credits"
log_mark
long="$(python3 -I -c 'print("X" * 201)')"
up CCLowerThird SetCredit "$(json '{"Credit": a[0]}' "$long")"
up CCLowerThird SetCredit '{"Credit": "A\nB\nC\nD"}'
sleep 1.5
expect_log LogCCGraphics "SetCredit refused: a credit of 201 characters" "201 characters"
expect_log LogCCGraphics "SetCredit refused: 4 credits" "four credits"
expect "$(o CCLowerThird)" DataCredit ""

finish
