#!/usr/bin/env bash
# Steps the pass chart through 10 states, DELAY seconds apart, via Remote Control (127.0.0.1 only), reading
# values back after each and checking the editor log. Ends PASS or FAILED.
# Attempts come from data/classics/rams_chiefs_2018.json through scripts/rams_chiefs.py (Rams 54, Chiefs 51,
# nflverse play-by-play, CC BY 4.0); final totals are the ground truth. Lines marked "test text" are made-up
# edits of those states, to hit a limit or a refusal.
#
#   scripts/test_passchart.sh
#   DELAY=5 scripts/test_passchart.sh    # slower
#
# Unreal must be open with level Main loaded and a CC Pass Chart placed (docs/PASSCHART.md).
# TAKE puts it in the card slot, so it takes the stat card or the shot chart out if one is on air.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/rc_lib.sh"
DELAY="${DELAY:-3}"

rc_up || exit 1
OBJ="$(find_actor CCPassChart)" || exit 1
echo "Pass chart: $OBJ"

CREDIT="Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0"
state() { python3 -I "$HERE/rams_chiefs.py" pass "$@"; }
send() { check_call "$OBJ" UpdatePassChart "$1"; }
# edit <python statements over s, the state> <state args...>: a hand-edited state (test text)
edit() { local code="$1"; shift; state "$@" | python3 -I -c "import json,sys; s=json.load(sys.stdin); $code; print(json.dumps(s))"; }

# adds_up: the zones plus NO LOCATION add up to the totals, and the markers drawn match them
adds_up() {
  local zones totals noloc c i t x nd out
  zones="$(read_prop "$OBJ" ShownZones)"; totals="$(read_prop "$OBJ" ShownTotals)"; noloc="$(read_prop "$OBJ" ShownNoLocation)"
  c="$(read_prop "$OBJ" MarkersComplete)"; i="$(read_prop "$OBJ" MarkersIncomplete)"; t="$(read_prop "$OBJ" MarkersTD)"
  x="$(read_prop "$OBJ" MarkersINT)"; nd="$(read_prop "$OBJ" MarkersNotDrawn)"
  if out="$(python3 -I -c '
import json, sys
zones = json.loads(sys.argv[1]); cmpatt, yds, td, ints = sys.argv[2].split("|"); noloc, c, i, t, x, nd = map(int, sys.argv[3:])
cmp_, att = map(int, cmpatt.split("/"))
zc = sum(int(z.split("|")[2].split("/")[0]) for z in zones); za = sum(int(z.split("|")[2].split("/")[1]) for z in zones)
zy = sum(int(z.split("|")[3]) for z in zones)
print(f"12 zones {zc}/{za}, {zy} yds + no location {noloc}; markers C{c} I{i} T{t} X{x}, not drawn {nd}; totals {sys.argv[2]}")
ok = len(zones) == 12 and za + noloc == att and zc <= cmp_ and c + i + t + x + nd == za and t == int(td) and x <= int(ints) and (noloc or (zc == cmp_ and zy == int(yds)))
sys.exit(0 if ok else 1)' "$zones" "$totals" "$noloc" "$c" "$i" "$t" "$x" "$nd")"; then ok "adds up: $out"; else bad "does not add up: $out"; fi
}
zone() { python3 -I -c 'import json,sys; z=json.loads(sys.argv[1]); w=sys.argv[2]; print(next((e for e in z if e.startswith(w+"|")), "<none>"))' "$(read_prop "$OBJ" ShownZones)" "$1"; }
expect_zone() { local got; got="$(zone "$1")"; if [ "$got" = "$2" ]; then ok "zone $2"; else bad "zone $1 = '$got', expected '$2'"; fi; }

trap 'rc_call "$OBJ" SetDataDelayed "{\"bDelayed\": false}" >/dev/null 2>&1 || true' EXIT
log_mark

step "1/10 CLEAR, Mahomes through Q1 3:33 (Hill 25-yd TD), TAKE: 5/6, 63 yds, the TD zone outlined"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
send "$(state --qb mahomes --upto 1:03:33)"
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" Slot Card
expect "$OBJ" bInTitleSafe True
echo "  canvas rect: $(read_prop "$OBJ" CanvasRect); $(read_prop "$OBJ" LastTakeIn)"
expect "$OBJ" ShownPasser "Patrick Mahomes"
expect "$OBJ" ShownTeam KC
expect "$OBJ" ShownTotals "5/6|63|1|0"
expect "$OBJ" ShownLatestZone "20+|left"
expect "$OBJ" ShownCredit "$CREDIT"
adds_up
sleep "$DELAY"

step "2/10 Goff through Q4 1:56, the 40-yd TD to Everett (26 air yards, right): 29/46, 409, 4 TD"
send "$(state --qb goff --upto 4:01:56)"
expect "$OBJ" ShownPasser "Jared Goff"
expect "$OBJ" ShownTeam LAR
expect "$OBJ" ShownTotals "29/46|409|4|0"
expect "$OBJ" ShownLatestZone "20+|right"
adds_up
sleep "$DELAY"

step "3/10 DATA DELAYED, then Goff's final arrives: 29/46 must stay; kicker reads DATA DELAYED"
check_call "$OBJ" SetDataDelayed '{"bDelayed": true}'
send "$(state --qb goff --final)"
expect "$OBJ" bDataDelayed True
expect "$OBJ" AttemptsValue 49
expect "$OBJ" ShownTotals "29/46|409|4|0"
sleep "$DELAY"

step "4/10 Data restored: Goff final 31/49, 413, 4 TD, 0 INT (ground truth); no zone outlined"
check_call "$OBJ" SetDataDelayed '{"bDelayed": false}'
expect "$OBJ" ShownTotals "31/49|413|4|0"
expect "$OBJ" ShownLatestZone ""
adds_up
sleep "$DELAY"

step "5/10 Mahomes final: 33/46, 478, 6 TD, 3 INT; zones as the data puts them"
send "$(state --qb mahomes --final)"
expect "$OBJ" ShownTotals "33/46|478|6|3"
expect "$OBJ" ShownNoLocation 0
expect "$OBJ" MarkersTD 6
expect "$OBJ" MarkersINT 3
expect "$OBJ" MarkersComplete 27
expect "$OBJ" MarkersIncomplete 10
expect_zone "20+|left" "20+|left|1/3|25"
expect_zone "20+|middle" "20+|middle|1/2|73"
expect_zone "0-9|right" "0-9|right|7/9|40"
expect_zone "behind|middle" "behind|middle|0/0|0"
adds_up
sleep "$DELAY"

step "6/10 No location (test text: one attempt's spot blanked): counted, not placed; NO LOCATION 1"
send "$(edit 's["Attempts"][0] = "||" + s["Attempts"][0].split("|", 2)[2]' --qb mahomes --final)"
expect "$OBJ" ShownTotals "33/46|478|6|3"
expect "$OBJ" ShownNoLocation 1
adds_up
sleep "$DELAY"

step "7/10 Refused (test text): a missing attempt, a bad direction, air without direction, yards on an incomplete, no credit, no passer"
send "$(edit 's["Attempts"].pop()' --qb mahomes --final)"
send "$(edit 's["Attempts"][0] = s["Attempts"][0].replace("|left|", "|long|").replace("|middle|", "|long|").replace("|right|", "|long|")' --qb mahomes --final)"
send "$(edit 'a = s["Attempts"][1].split("|"); a[1] = ""; s["Attempts"][1] = "|".join(a)' --qb mahomes --final)"
send "$(edit 'i = next(k for k, a in enumerate(s["Attempts"]) if a.split("|")[2] == "I"); a = s["Attempts"][i].split("|"); a[3] = "5"; s["Attempts"][i] = "|".join(a)' --qb mahomes --final)"
send "$(edit 's["Credit"] = " "' --qb mahomes --final)"
send "$(edit 's["Passer"] = ""' --qb mahomes --final)"
expect "$OBJ" ShownTotals "33/46|478|6|3"
expect "$OBJ" ShownNoLocation 1
sleep "$DELAY"

step "8/10 Over-full zone (test text: 20 incompletions 0-9 left): 0/20, 16 markers, 4 not drawn"
send "$(edit 's.update(Attempts=[f"5|left|I|0|{k + 1}" for k in range(20)], CmpAtt="0-20", Yards=0, TD=0, INT=0, Latest=20)' --qb mahomes --final)"
expect_zone "0-9|left" "0-9|left|0/20|0"
expect "$OBJ" MarkersIncomplete 16
expect "$OBJ" MarkersNotDrawn 4
expect "$OBJ" ShownLatestZone "0-9|left"
adds_up
sleep "$DELAY"

step "9/10 Back to Mahomes final"
send "$(state --qb mahomes --final)"
expect "$OBJ" ShownTotals "33/46|478|6|3"
expect "$OBJ" MarkersNotDrawn 0
sleep "$DELAY"

step "10/10 CLEAR then TAKE"
check_call "$OBJ" TakeOut '{}'
sleep 1
expect "$OBJ" bOnAir False
check_call "$OBJ" TakeIn '{}'
sleep 1
expect "$OBJ" bOnAir True
expect "$OBJ" ShownTotals "33/46|478|6|3"
adds_up

step "Editor log since the test started"
log_since 'LogCCPassChart|LogCCGraphics: .*CCPassChart' | sed 's/^/  /'
expect_log LogCCPassChart 'UpdatePassChart received while data is delayed' "update held while delayed"
expect_log LogCCPassChart 'UpdatePassChart refused: attempts don'"'"'t add up to the official totals: plotted 45 + no location 0 = 45 att' "missing attempt refused"
expect_log LogCCPassChart 'has a direction that isn'"'"'t left, middle or right; dropped.' "bad direction dropped"
expect_log LogCCPassChart 'has air yards or a direction but not both; dropped.' "half a location dropped"
expect_log LogCCPassChart 'has yards that aren'"'"'t a whole number (0 unless complete); dropped.' "yards on an incomplete dropped"
expect_log LogCCPassChart 'UpdatePassChart refused: Credit is empty' "no credit refused"
expect_log LogCCPassChart 'UpdatePassChart refused: Passer is empty' "no passer refused"

finish
