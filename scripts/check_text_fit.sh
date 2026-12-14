#!/usr/bin/env bash
# check_text_fit.sh: runs the whole demo once, fast (FIT_PASS=1: 20x, short holds, checks don't stop it), and lists
# every text the editor's fit audit found outside its own plate (ACCGraphicBase::OnAuditTicker logs "TEXTFIT|...":
# graphic, part, text, overflow left/top/right/bottom px). Exit 1 if there are any.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LOG="$HOME/Library/Logs/Unreal Engine/CommonCourtBroadcastEditor/CommonCourtBroadcast.log"
from=$(( $(wc -l < "$LOG") + 1 ))
FIT_PASS=1 COUNTDOWN=0 bash "$HERE/demo.sh" "$@"
sleep 1
found="$(tail -n +"$from" "$LOG" | grep -o 'TEXTFIT|.*' | sort -u)"
if [ -z "$found" ]; then echo "TEXT FIT: PASS (every text inside its plate)"; exit 0; fi
echo "TEXT FIT: FAIL ($(wc -l <<<"$found" | tr -d ' ') overflow(s); graphic | part | text | left/top/right/bottom px)"
sed 's/^TEXTFIT|/  /; s/|/ | /g' <<<"$found"
exit 1
