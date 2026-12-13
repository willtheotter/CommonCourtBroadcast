#!/usr/bin/env bash
# Baseball video: 2024 World Series Game 1, then Ohtani's 2025 NLCS Game 4.
# Segments, CLEAR and checks: scripts/demo_lib.sh. Replays at 3x, key moments held 11 s with a camera push-in,
# each Classic opened by its section lower third with that date's ON THIS DAY crawl, CLEAR at the start,
# between segments and at the end. Data and credits: docs/DEMO.md.
#
#   scripts/demo_baseball.sh              # 3-second countdown, then the run
#   COUNTDOWN=0 scripts/demo_baseball.sh
#
# Unreal open with level Main, all graphics and the CC Camera Rig placed, the editor in front. Start the screen
# recording, then run this. Talks to 127.0.0.1:30010 only.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/demo_lib.sh"
run_demo ws ohtani
