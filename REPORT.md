# Report: unattended run, 2026-12-12

All nine items are done. Two pieces need you (NEEDS_WILL.md): one clean end-to-end run of `scripts/demo.sh`,
and the video recordings.

## Update, 2026-12-13: 11:11 demo

- `scripts/demo.sh` passed end to end, with Unreal in front, in 11:14.4 (target 11:11 ±5 s): every ground-truth
  check, camera cue, the 13 push-in peak frames and every checkpoint passed; no text outside its plate.
- Every push-in now solves its anchor and zoom against the predicted peak frame, so each on-air graphic stays
  inside title safe; the peak-frame check is unchanged.
- Each segment has a replay speed and a time budget (README "Time budgets"); Super Bowl LI is cut the most (about
  3:00 to 1:36). The sport videos use the same pacing.
- New text fit audit (`scripts/check_text_fit.sh`). It found the leader tower's footer below its plate (fixed); the
  pitch card and spray chart notes were shortened, in caps.
- Credit strip: Kobe's ESPN credit appears once.
- CLEAR is about 4 s (was 8-10). Daytona's top-down clip is darker behind the graphics.
- Timing depends on the editor keeping its frame rate: leave the Mac alone while recording.

## What's done

| # | Item | Result |
|---|---|---|
| 1 | Moving-text smear | Fixed: FXAA instead of TSR, no motion blur, the crawl moves in whole pixels. New motion check `scripts/test_motion.sh`: PASS |
| 2 | Camera rig, shot chart, spray chart | CC Camera Rig (PushIn, OrbitCourt, Program) with `scripts/test_camera.sh`: PASS. Shot chart court inside title safe; spray chart labels clear of markers |
| 3 | ON THIS DAY | All seven dates. The approved items are listed in DECISIONS.md. `verify_on_this_day.py`: PASS |
| 4 | Super Bowl LI (Brady) | nflverse 2016 play-by-play. Every ground-truth number verified. Football bug, Brady's pass chart by zone, QB line card, DOWN 28–3, White's line. Replay with `--dry-run`, `--jump`, `--hold`, `--camera` and a truth check: PASS live |
| 5 | Ohtani, 2025 NLCS Game 4 | Retrosheet's 2025 post-season files were already out, so the play-by-play comes from Retrosheet. Innings settled from the data: **6.0** (18 outs; two batters faced in the 7th without an out). Pitch sequences for all ten strikeouts, spray chart of his three home runs, two-way stat card. Replay with `--dry-run`, `--jump`, `--highlights` and a truth check: PASS live |
| 6 | CLEAR | `scripts/clear_all.sh`: everything off air, DATA DELAYED off, camera to Program, then an empty-frame check. Plus `scripts/rundown.sh` with C = CLEAR: PASS live |
| 7 | Videos | `demo_basketball.sh`, `demo_football.sh`, `demo_baseball.sh`, `demo_racing.sh` and `demo.sh`, built on segments in `scripts/demo_lib.sh` |
| 8 | Final test | Every check PASS (below). All four sport videos PASS live. `demo.sh` passed six of seven segments (see below). Not rendered: one command per video is below |
| 9 | Docs, push | README (timelines, data credits), CHEATSHEET.md, this report. Main pushed; caffeinate stopped |

## Test results (final pass, Unreal in front)

- **Ground truth**, all PASS: `verify_g7`, `verify_rams_chiefs`, `verify_sb51`, `verify_ws_g1`, `verify_nlcs_g4`,
  `verify_daytona16`, `verify_on_this_day`, `test_onair_codes`.
- **Dry runs**, all PASS: Game 7; Kobe (exit 0); Rams–Chiefs full and `--jump`; Super Bowl LI full and `--jump`;
  WS G1 full and `--jump`; NLCS G4 full, `--jump` and `--highlights`; Daytona full and `--jump`.
- **Graphic tests**, all PASS, with times:

  | Test | Time | Test | Time | Test | Time |
  |---|---|---|---|---|---|
  | scorebug | 12 s | footballbug | 40 s | photofinish | 28 s |
  | ticker | 41 s | qbduel | 38 s | slots | 31 s |
  | crawl | 41 s | passchart | 37 s | textpixels | 7 s |
  | lowerthird | 32 s | baseballbug | 43 s | camera | 38 s |
  | statcard | 35 s | pitchsequence | 35 s | **motion** | 20 s |
  | shotchart | 39 s | spraychart | 36 s | | |
  | leadertower | 34 s | | | | |

  CLEAR after the tests: empty frame.
- **Live replays**, every ground-truth check PASS:
  - Super Bowl LI `--jump`: 2:04 at 5x;
  - NLCS G4 `--highlights`: 2:06 at 5x;
  - Daytona through the rundown, with CLEAR before and after.
- **Videos, live**, every replay truth check, camera cue and frame checkpoint PASS:
  - basketball 2:08;
  - football 3:33;
  - baseball 4:30;
  - racing 1:04.
- **`demo.sh`, full run**, about 11 minutes:
  - Game 7, Kobe, Rams–Chiefs, Super Bowl LI, World Series G1 and Ohtani all passed every check. Ohtani ended
    at 9:58.
  - Then the editor was quit from outside the run, at 21:59. It was an orderly exit, not a crash, and nothing
    in the scripts quits it. The CLEAR after Ohtani couldn't reach Remote Control.
  - I reopened the editor and reran twice. Both reruns ran with another app in front and the machine in use
    (idle 0 s), so the editor was throttled and Kobe's court orbit missed its 15 s window.
  - I stopped rather than keep pulling the editor forward over someone using the Mac. The clean rerun is
    NEEDS_WILL item 2.

## Commits (all on main)

| Commit | What |
|---|---|
| fc1612c | Moving text stays sharp: FXAA, no motion blur, whole-pixel crawl, viewport motion check |
| 892b6d0 | CC Camera Rig (with Content/Main.umap: rig placed) |
| cc86287 | Shot chart court aimed at the camera; spray chart letters clear of markers |
| 45a98a2 | Crawl run moves in whole pixels; test writes skip undo |
| 6616a99 | ON THIS DAY: Feb 5, 2017 and Oct 17, 2025 |
| 6ca4a9d | DECISIONS: the approved ON THIS DAY items |
| 8739de9 | Classic: Super Bowl LI |
| 57646bb | Classic: 2025 NLCS Game 4 (Ohtani) |
| 1a2dfee | CLEAR and the rundown |
| c2afe7b | Videos: segments, four sport videos, the full demo, camera push-ins |
| 9b45ab3 | Final test results, README timelines and credits, CHEATSHEET.md |
| (next) | This report |

Pushes: cc86287, then 57646bb, then the final push with this report. The secret scan ran before each push: no
secret patterns, no attribution lines, no sensitive file names. No force-push, no branch deleted,
`backup-before-token-rewrite` never pushed. "Allow Any Remote Function Call" stays off, and Remote Control is
localhost only. No website deploy.

## Decisions

All decisions are in DECISIONS.md, each with its reason. The main ones:

- **Anti-aliasing.** FXAA instead of TSR, because TSR smeared and doubled moving text.
- **Super Bowl LI data.** Spikes count as pass attempts, which gives Ryan's official 17/23. The QB duel serves as
  the "QB line card" because it carries a credit line.
- **Ohtani data.** Retrosheet for play-by-play. Wikipedia, at pinned revisions, only for the sweep, the NLCS MVP
  and "first pitcher in history".
- **Ohtani on air.** Innings shown as 6.0. The pitch card is on air only for his plate appearances.
- **The rundown.** None existed, so `scripts/rundown.sh` is new.
- **demo.sh length.** About 11 minutes, not 8. Seven Classics at 5x with 7 s holds don't fit, and every replay
  already uses its shortest mode.
- **Camera.** Push-ins come from inside the replays (`--camera`), so each lands on its held moment. A refused cue
  stops a demo.
- **Recordings.** Not rendered unattended (see below).

## NEEDS_WILL items

1. **`Content/Main.umap`**: resolved. Both saves (20:49, 21:59) were yours; the level is committed.
2. **One clean `scripts/demo.sh` run** with the editor in front.
3. **Recording the videos** (commands below).

## What each video shows

| Video | Shows |
|---|---|
| `demo_basketball.sh` | Game 7: score bug through the quarters, THE BLOCK and THE SHOT with push-ins, FINAL 93–89 with the stat card; ON THIS DAY June 19, 2016. Kobe's 81: shot chart, his last 13 shots, the final line (81 pts) with a court orbit, DATA DELAYED and restored; ON THIS DAY Jan. 22, 2006 |
| `demo_football.sh` | Rams–Chiefs from Q4 2:55: football bug, QB duel / pass chart, Everett's go-ahead TD with a push-in, FINAL 54–51; ON THIS DAY Nov. 19, 2018. Super Bowl LI from the tying drive: Brady's pass chart and the QB line card, Amendola's tying 2-pt catch and White's OT touchdown with push-ins, FINAL/OT 34–28, White's line, 31 STRAIGHT POINTS, FIRST SUPER BOWL DECIDED IN OT; ON THIS DAY Feb. 5, 2017 |
| `demo_baseball.sh` | World Series G1, bottom of the 10th pitch by pitch: Freeman's walk-off grand slam with a push-in, FINAL/10, the spray chart; ON THIS DAY Oct. 25, 2024. Ohtani: his three home runs pitch by pitch with his spray chart, STRIKEOUT NO. 10, his exit line (6.0 IP, 0 R, 10 K), five push-ins, FINAL 5–1, the two-way stat card, SWEEP 4–0 · NLCS MVP, FIRST PITCHER WITH 3 HR, 10 K; ON THIS DAY Oct. 17, 2025 |
| `demo_racing.sh` | Daytona 500, the last lap: leader tower, Hamlin takes the lead, the official finish, the 0.010 s photo finish with a push-in, the tower paging all 40; ON THIS DAY Feb. 21, 2016 |
| `demo.sh` | All seven, in that order, with CLEAR between them |

Timelines from the live runs are in README.md, under Demo.

## Recording the videos (not done unattended)

Two things stopped me recording them myself:

- **Frame capture.** The in-engine capture takes at most 30 frames per call and analyses each one, so continuous
  recording would need a new recorder in C++.
- **Permissions.** Screen capture and writing to ~/Desktop can raise macOS permission prompts.

To record one, put the viewport full screen (game view on, F11), keep the editor in front, and run that video's
command. Screen capture needs Screen Recording permission for the terminal. Find the screen's device name with
`/opt/homebrew/bin/ffmpeg -f avfoundation -list_devices true -i ""`; the commands use "Capture screen 0".

```bash
mkdir -p ~/Desktop/broadcast-videos && /opt/homebrew/bin/ffmpeg -loglevel error -f avfoundation -capture_cursor 0 -framerate 30 -i "Capture screen 0:none" -c:v libx264 -preset veryfast -pix_fmt yuv420p -y ~/Desktop/broadcast-videos/demo_basketball.mp4 & FF=$!; COUNTDOWN=0 scripts/demo_basketball.sh; kill -INT $FF
```

```bash
mkdir -p ~/Desktop/broadcast-videos && /opt/homebrew/bin/ffmpeg -loglevel error -f avfoundation -capture_cursor 0 -framerate 30 -i "Capture screen 0:none" -c:v libx264 -preset veryfast -pix_fmt yuv420p -y ~/Desktop/broadcast-videos/demo_football.mp4 & FF=$!; COUNTDOWN=0 scripts/demo_football.sh; kill -INT $FF
```

```bash
mkdir -p ~/Desktop/broadcast-videos && /opt/homebrew/bin/ffmpeg -loglevel error -f avfoundation -capture_cursor 0 -framerate 30 -i "Capture screen 0:none" -c:v libx264 -preset veryfast -pix_fmt yuv420p -y ~/Desktop/broadcast-videos/demo_baseball.mp4 & FF=$!; COUNTDOWN=0 scripts/demo_baseball.sh; kill -INT $FF
```

```bash
mkdir -p ~/Desktop/broadcast-videos && /opt/homebrew/bin/ffmpeg -loglevel error -f avfoundation -capture_cursor 0 -framerate 30 -i "Capture screen 0:none" -c:v libx264 -preset veryfast -pix_fmt yuv420p -y ~/Desktop/broadcast-videos/demo_racing.mp4 & FF=$!; COUNTDOWN=0 scripts/demo_racing.sh; kill -INT $FF
```

```bash
mkdir -p ~/Desktop/broadcast-videos && /opt/homebrew/bin/ffmpeg -loglevel error -f avfoundation -capture_cursor 0 -framerate 30 -i "Capture screen 0:none" -c:v libx264 -preset veryfast -pix_fmt yuv420p -y ~/Desktop/broadcast-videos/demo.mp4 & FF=$!; COUNTDOWN=0 scripts/demo.sh; kill -INT $FF
```

## Data credits for the new Classics

- **Super Bowl LI.** Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0. The overtime fact is from
  Wikipedia's "Super Bowl LI", revision 1391201419, CC BY-SA 4.0.
- **2025 NLCS Game 4.** "The information used here was obtained free of charge from and is copyrighted by
  Retrosheet. Interested parties may contact Retrosheet at "www.retrosheet.org"." Facts from Wikipedia, CC BY-SA
  4.0: "2025 National League Championship Series" (revision 1388951658) and "Shohei Ohtani" (revision 1388975095).
