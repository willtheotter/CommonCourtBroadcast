#!/usr/bin/env bash
# The full video (about 20 minutes): Game 7, Kobe's 81, Rams-Chiefs, Super Bowl LI, World Series Game 1, Ohtani's NLCS Game 4, Daytona.
# Segments, CLEAR and checks: scripts/demo_lib.sh. Replays at 3x, key moments held 11 s with a camera push-in,
# each Classic opened by its section lower third with that date's ON THIS DAY crawl, CLEAR at the start,
# between segments and at the end. Data and credits: docs/DEMO.md.
#
#   scripts/demo.sh              # 3-second countdown, then the run
#   COUNTDOWN=0 scripts/demo.sh
#
# Unreal open with level Main, all graphics and the CC Camera Rig placed, the editor in front. Start the screen
# recording, then run this. Talks to 127.0.0.1:30010 only.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/demo_lib.sh"
DEMO_TOTAL=671; [ "${FIT_PASS:-0}" = 1 ] && DEMO_TOTAL=0   # 11:11 from "starting in" to "Done" (seg_pace budgets; the end slate takes up the rest)
run_demo g7 kobe rams brady ws ohtani daytona
