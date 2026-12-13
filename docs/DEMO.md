# The demo videos

Five scripts, one per sport plus the full run. All of them use the segments in `scripts/demo_lib.sh`:

| Script | Segments | Length (live) |
|---|---|---|
| `scripts/demo_basketball.sh` | Game 7, then Kobe's 81 | about 2:10 |
| `scripts/demo_football.sh` | Rams 54, Chiefs 51, then Super Bowl LI (Brady) | about 3:35 |
| `scripts/demo_baseball.sh` | World Series 2024 Game 1, then Ohtani's 2025 NLCS Game 4 | about 4:30 |
| `scripts/demo_racing.sh` | Daytona 500, 2016 | about 1:05 |
| `scripts/demo.sh` | all seven, in that order | about 11 minutes |

```bash
scripts/demo.sh
```

`COUNTDOWN=0` skips the 3-second countdown. Start the screen recording, then run the script, with the editor in
front: the crawl and the camera follow its frame rate.

## Every video

- **Start, between segments and end: CLEAR** (`scripts/clear_all.sh`, [RUNDOWN.md](RUNDOWN.md)). Everything goes
  off air, DATA DELAYED goes off, and the camera goes back to Program. An empty frame is checked each time.
- **Each Classic opens with a section lower third** (REPLAY tag). Game 7, Super Bowl LI and the NLCS use their
  replay's own opener, which carries the data credit.
- **The ticker crawls ON THIS DAY** news for that Classic's date ([ON_THIS_DAY.md](ON_THIS_DAY.md)).
- **Replays run at 5x.** Key moments are held 7 s, each with a slow camera push-in toward the graphic that carries
  the moment ([CAMERA.md](CAMERA.md)). Kobe's 81 instead gets an orbit around the court on his final line.
- **Each segment ends with a frame check** of its final state ([FRAME.md](FRAME.md)), then a 6 s hold.

The run stops at the first failure: a refused call, a failed ground-truth check in a replay, a camera cue the rig
refuses, or a frame with the wrong graphics, a blocked string, stray ink or overlaps. Each replay's ground-truth
check is printed under its segment; frames are saved to `Saved/CCChecks/demo-<name>.png`.

**Why about 11 minutes, not 8.** Seven Classics at 5x, with 7 s holds, don't fit in 8 minutes. The replays
are already their shortest parts:

- Rams–Chiefs, World Series Game 1 and Daytona use `--jump`.
- Super Bowl LI uses `--jump`: from the tying drive through overtime.
- Ohtani uses `--highlights`: his three home runs, the 10th strikeout and his exit.

## What each segment shows

| Segment | Graphics | Key moments (push-in, 7 s) | Ends on |
|---|---|---|---|
| Game 7 ([G7.md](G7.md)) | score bug, lower thirds, stat card, ticker | THE BLOCK, THE SHOT | FINAL 93–89, the stat card |
| Kobe's 81 ([SHOTCHART.md](SHOTCHART.md)) | shot chart, ticker | his final line (orbit); DATA DELAYED shown and restored | FG 28-46, 81 points |
| Rams–Chiefs ([RAMS_CHIEFS.md](RAMS_CHIEFS.md)) | football bug, QB duel, pass chart, lower thirds, ticker | Everett's 40-yd touchdown | FINAL 54–51, the QB duel |
| Super Bowl LI ([SUPER_BOWL_51.md](SUPER_BOWL_51.md)) | football bug, Brady's pass chart, QB line card, lower thirds, stat card, ticker | Amendola's tying 2-pt catch, White's OT touchdown | FINAL/OT 34–28, White's line |
| World Series G1 ([WS_G1.md](WS_G1.md)) | baseball bug, pitch card, spray chart, lower thirds, ticker | Freeman's walk-off grand slam | FINAL/10, the spray chart |
| Ohtani, NLCS G4 ([NLCS_G4.md](NLCS_G4.md)) | baseball bug, pitch card, spray chart, lower thirds, stat card, ticker | each home run, the 10th strikeout, his exit | FINAL 5–1, his two-way line |
| Daytona 500 ([DAYTONA16.md](DAYTONA16.md)) | leader tower, lower thirds, photo finish card, ticker | the photo finish (0.010 s) | the photo finish card |

## Data and credits

| Classic | Source | Licence / terms | Credit on air |
|---|---|---|---|
| Game 7 | Wikipedia, "2016 NBA Finals" and "The Block (basketball)" | CC BY-SA 4.0 | opener lower third |
| Kobe's 81 | the common-court web app's timeline (ESPN play-by-play), read in place, never copied | Disney's terms; personal, non-commercial use | the shot chart |
| Rams–Chiefs | nflverse 2018 play-by-play | CC BY 4.0 | QB duel, pass chart |
| Super Bowl LI | nflverse 2016 play-by-play; Wikipedia "Super Bowl LI" (revision 1391201419) for the overtime fact | CC BY 4.0; CC BY-SA 4.0 | opener, pass chart, QB line card; the overtime lower third |
| World Series G1 | Retrosheet 2024 post-season event files | Retrosheet notice | pitch card, spray chart |
| Ohtani, NLCS G4 | Retrosheet 2025 post-season event files; Wikipedia "2025 National League Championship Series" (1388951658) and "Shohei Ohtani" (1388975095) for the sweep, MVP and "first pitcher" facts | Retrosheet notice; CC BY-SA 4.0 | opener, pitch card, spray chart; the two fact lower thirds |
| Daytona 500 | Wikipedia, "2016 Daytona 500" | CC BY-SA 4.0 | leader tower, photo finish card |
| ON THIS DAY | Wikipedia, Portal:Current events (pinned revisions) | CC BY-SA 4.0 | crawled after the last item |

Retrosheet's notice: *The information used here was obtained free of charge from and is copyrighted by
Retrosheet. Interested parties may contact Retrosheet at "www.retrosheet.org".*

No logos. Every name is plain text.
