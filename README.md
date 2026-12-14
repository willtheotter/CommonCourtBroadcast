# CommonCourtBroadcast

Broadcast graphics built as C++ actors in Unreal Engine 5.9 and driven by the Remote Control API.
Each graphic is created entirely in code, and a single HTTP call updates all its values at once.

- [docs/FRAME.md](docs/FRAME.md): the clean program frame: unlit material, black background, 16:9 Cine Camera with title safe, Barlow Condensed.
- [docs/GRAPHICS.md](docs/GRAPHICS.md): the shared base (`ACCGraphicBase`): palette and font in one place, DATA DELAYED, TakeIn/TakeOut transitions, and the allowlist.
- [docs/SCOREBUG.md](docs/SCOREBUG.md): the score bug.
- [docs/LOWERTHIRD.md](docs/LOWERTHIRD.md): the lower third (headline, subtitle, tag, accent; sizes to its text; staged take in/out).
- [docs/STATCARD.md](docs/STATCARD.md): the team / player stat card (3–5 rows, change underlines, rows staggered in).
- [docs/SHOTCHART.md](docs/SHOTCHART.md): the shot chart: Kobe's 81 on a 3D half court, with a replay script.
- [docs/TICKER.md](docs/TICKER.md): the score ticker (a crawl that keeps its place on updates, clean edges), and its crawl mode.
- [docs/ON_THIS_DAY.md](docs/ON_THIS_DAY.md): the ON THIS DAY news crawl during each Classic.
- [docs/FOOTBALLBUG.md](docs/FOOTBALLBUG.md): the football score bug (down & distance, possession diamond, REPLAY tag).
- [docs/PASSCHART.md](docs/PASSCHART.md): a quarterback's passes by zone (air yards × direction), refused unless they add up.
- [docs/QBDUEL.md](docs/QBDUEL.md): two quarterbacks' lines side by side, changes underlined.
- [docs/RAMS_CHIEFS.md](docs/RAMS_CHIEFS.md): the Classic Rams 54, Chiefs 51 replay into all of them, with a ground-truth check.
- [docs/BASEBALLBUG.md](docs/BASEBALLBUG.md): the baseball score bug (inning arrow, count, outs, bases diamond, REPLAY tag).
- [docs/WS_G1.md](docs/WS_G1.md): the Classic 2024 World Series Game 1 replay, pitch by pitch, with a ground-truth check.
- [docs/DAYTONA16.md](docs/DAYTONA16.md): the Classic 2016 Daytona 500 replay, lap by lap, with a ground-truth check.
- [docs/LEADERTOWER.md](docs/LEADERTOWER.md): the racing leader tower (running order or laps led, paged, its own tower slot).
- [docs/PHOTOFINISH.md](docs/PHOTOFINISH.md): the photo finish card (the winning margin exactly as written, top 4, laps led).
- [docs/SPRAYCHART.md](docs/SPRAYCHART.md): balls in play on a generic field by result, filtered by batter, refused unless they add up.
- [docs/PITCHSEQUENCE.md](docs/PITCHSEQUENCE.md): one at-bat pitch by pitch (shape + letter, count after each), no location or speed.
- [docs/SUPER_BOWL_51.md](docs/SUPER_BOWL_51.md): the Classic Super Bowl LI replay (Brady, down 28–3, the first overtime Super Bowl), with a ground-truth check.
- [docs/NLCS_G4.md](docs/NLCS_G4.md): the Classic 2025 NLCS Game 4 replay (Ohtani: 3 HR, 10 K), pitch by pitch or highlights, with a ground-truth check.
- [docs/CAMERA.md](docs/CAMERA.md): the CC Camera Rig: slow push-ins and a court orbit on ProgramCamera, always back on the program frame.
- [docs/RUNDOWN.md](docs/RUNDOWN.md): CLEAR (`scripts/clear_all.sh`) and the operator's rundown.
- [docs/DEMO.md](docs/DEMO.md): the five demo videos, their segments and data credits.
- [CHEATSHEET.md](CHEATSHEET.md): every operator command on one page.

## Architecture

```
score data (script / local tool)
   └─ PUT http://127.0.0.1:30010/remote/object/call   (allowlisted functions only)
        └─ actors in level Main, all on ACCGraphicBase
             ├─ ACCScoreBug    UpdateScoreBug(Home, HomeScore, Away, AwayScore, Clock, Status)
             ├─ ACCLowerThird  UpdateLowerThird(Headline, Subtitle, Tag, AccentColor)
             ├─ ACCStatCard    UpdateStatCard(Title, Away…, Home…, Stats[])
             ├─ ACCShotChart   UpdateShotChart(Player, Shots[], Latest, FG, ThreePT, FT)
             ├─ ACCTicker      UpdateTicker(Label, Items[])
             ├─ ACCFootballBug UpdateFootballBug(Away…, Home…, Quarter, Clock, Status, Down, Distance, …, Tag)
             ├─ ACCPassChart   UpdatePassChart(Passer, Team, Attempts[], Latest, CmpAtt, Yards, TD, INT, Credit)
             ├─ ACCQBDuel      UpdateQBDuel(Away…, Home…, Credit)
             ├─ ACCBaseballBug UpdateBaseballBug(Away…, Home…, Inning, Half, Status, Outs, Balls, Strikes, bases…, Tag)
             ├─ ACCSprayChart  UpdateSprayChart(Team, Batter, Balls[], Latest, BIP, 1B, 2B, 3B, HR, Credit)
             ├─ ACCPitchSequence UpdatePitchSequence(Batter, Team, Pitcher, Team, Situation, Pitches[], Count, Result, Credit)
             ├─ ACCLeaderTower UpdateLeaderTower(Mode, Title, Lap, Laps, Rows[], Page, LeadChanges, Highlight, Tag, Credit)
             ├─ ACCPhotoFinish UpdatePhotoFinish(Title, Margin, Rows[], Laps, LeadChanges, Tag, Credit)
             └─ every one:     SetDataDelayed(bool) → DATA DELAYED, holds values
                               TakeIn() / TakeOut()  → animated on / off air
```

Each Update call is atomic: it checks everything first and either applies all of it or refuses it with a
logged reason. Long names are trimmed with a warning; bad rows, shots or items are dropped with a warning,
never guessed or cut.

Where each graphic sits (the web app's 1920×1080 canvas, relative to the score bug at world `0, 100, 0`;
every one has Rotation `Z -90`):

| Actor | Canvas box | Location |
|---|---|---|
| CC Score Bug | 800×186 | `X 0, Y 100, Z 0` |
| CC Lower Third | 1100×140 | `X -150, Y 100, Z -723` |
| CC Stat Card | 640×500 | `X -1008, Y 100, Z -323` |
| CC Shot Chart | 600×740 | `X -1028, Y 100, Z -373` (the stat card's spot: one card at a time, as on the web) |
| CC Ticker | 1728×56 | `X -464, Y 100, Z -847` |
| CC Football Bug | 760×110 | `X 20, Y 100, Z 38` (the score bug's corner; one bug at a time) |
| CC Pass Chart | 600×740 | `X -1028, Y 100, Z -373` (the shot chart's spot) |
| CC QB Duel | 640×500 | `X -1008, Y 100, Z -323` (the stat card's spot) |
| CC Baseball Bug | 760×110 | `X 20, Y 100, Z 38` (the football bug's spot) |
| CC Spray Chart | 600×740 | `X -1028, Y 100, Z -373` (the pass chart's spot) |
| CC Pitch Sequence | 640×500 | `X -1008, Y 100, Z -323` (the QB duel's spot) |
| CC Leader Tower | 400×530 | `X 200, Y 100, Z -374` (left side, under the bug, above the lower third) |
| CC Photo Finish | 640×500 | `X -1008, Y 100, Z -323` (the QB duel's spot) |

An actor's location is its graphic's centre (canvas box without the REPLAY tag). Slots, overlaps and title safe:
[docs/GRAPHICS.md](docs/GRAPHICS.md#slots).

- `Source/CommonCourtBroadcast/CCGraphicBase.*` is the shared base and `CCGraphicsSettings.*` the palette (Project Settings → Common Court Graphics).
- `Source/CommonCourtBroadcast/CCScoreBug.*` is the score bug. Its layout is recalculated in `OnConstruction` from editable pixel values (800×186 plate), and the shapes and text are unlit.
- `Source/CommonCourtBroadcast/CCLowerThird.*` is the lower third (1100×140 box; the plate sizes to its text).
- `Source/CommonCourtBroadcast/CCStatCard.*` is the stat card (640×500 box).
- `Source/CommonCourtBroadcast/CCShotChart.*` is the shot chart (600×740 box, court in 3D).
- `Source/CommonCourtBroadcast/CCTicker.*` is the ticker (1728×56 box).
- `scripts/rc_scorebug.sh` provides the `describe`, `update`, `delayed on|off` and `take in|out` commands.
- `scripts/test_scorebug.sh` is the score bug's end-to-end test.
- `scripts/rc_lowerthird.sh` / `test_lowerthird.sh` and `scripts/rc_statcard.sh` / `test_statcard.sh` do the same for the lower third and the stat card, on the shared helpers in `scripts/rc_lib.sh`.
- `scripts/rc_ticker.sh`, `scripts/test_ticker.sh` and `scripts/test_crawl.sh` drive and test the ticker.
- `scripts/demo.sh` runs every graphic on and off in about 6 minutes, with a frame check after each sport, for a screen recording (see [Demo](#demo)).
- `scripts/rc_footballbug.sh`, `rc_passchart.sh` and `rc_qbduel.sh` drive the football graphics (any moment of Rams–Chiefs with `state …`); `test_footballbug.sh`, `test_passchart.sh` and `test_qbduel.sh` test them, and `replay_rams_chiefs.py` replays the game. `rams_chiefs.py` builds every state from the processed timeline; `build_rams_chiefs.py` and `verify_rams_chiefs.py` make and check that timeline.
- `scripts/rc_baseballbug.sh`, `rc_spraychart.sh` and `rc_pitchsequence.sh` drive the baseball graphics (any moment of 2024 World Series Game 1 with `state …`); `test_baseballbug.sh`, `test_spraychart.sh` and `test_pitchsequence.sh` test them, and `replay_ws_g1.py` replays the game. `ws_g1.py` builds every state from the processed timeline; `build_ws_g1.py` and `verify_ws_g1.py` make and check that timeline.
- `scripts/rc_leadertower.sh` and `rc_photofinish.sh` drive the racing graphics (any lap of the 2016 Daytona 500, or the finish, with `state …`) and `test_leadertower.sh` and `test_photofinish.sh` test them, and `replay_daytona16.py` replays the race. `daytona16.py` builds every state from the processed results; `build_daytona16.py` and `verify_daytona16.py` make and check them.
- `scripts/test_slots.sh` checks every graphic's slot, spot and title safe; `test_onair_codes.py` the on-air team codes.
- `scripts/test_shotchart.sh` tests the shot chart, and `scripts/replay_shotchart.py` replays Kobe's 81 into it at 1x, 5x or 20x. Both read the timeline from the common-court web app in place; it isn't copied into this repo.
- `Config/DefaultRemoteControl.ini` and `Config/DefaultEngine.ini` hold the security settings below.

## Requirements

- macOS on Apple Silicon.
- Unreal Engine 5.9, installed by the launcher at `/Users/Shared/Epic Games/UE_5.9`.
- Xcode 26.x. Xcode 26.6 is tested; the engine accepts Xcode 15.2 to 27.9, per `Engine/Config/Apple/Apple_SDK.json`.
- Python 3, used by the scripts to build JSON.

## Build

Close Unreal, then:

```bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" CommonCourtBroadcastEditor Mac Development -project="$PWD/CommonCourtBroadcast.uproject" -waitmutex
```

Then open `CommonCourtBroadcast.uproject`. If Unreal asks "Rebuild modules?", answer Yes.

In the level, the actor needs an Offline font with the distance-field option and an unlit material with a `Color` parameter. [docs/SCOREBUG.md](docs/SCOREBUG.md) explains both.

## Test

With Unreal open (in front) and level `Main` loaded, one script per graphic:

```bash
scripts/test_scorebug.sh
```

```bash
scripts/test_lowerthird.sh
```

```bash
scripts/test_statcard.sh
```

```bash
scripts/test_shotchart.sh
```

```bash
scripts/test_ticker.sh
```

```bash
scripts/test_crawl.sh
```

```bash
scripts/test_footballbug.sh
```

```bash
scripts/test_passchart.sh
```

```bash
scripts/test_qbduel.sh
```

```bash
scripts/test_baseballbug.sh
```

```bash
scripts/test_spraychart.sh
```

```bash
scripts/test_pitchsequence.sh
```

```bash
scripts/test_leadertower.sh
```

```bash
scripts/test_photofinish.sh
```

```bash
scripts/test_slots.sh
```

```bash
scripts/test_textpixels.sh
```

Without Unreal:

```bash
python3 -I scripts/verify_rams_chiefs.py
```

```bash
python3 -I scripts/test_onair_codes.py
```

```bash
scripts/replay_rams_chiefs.py --dry-run
```

```bash
python3 -I scripts/verify_ws_g1.py
```

```bash
scripts/replay_ws_g1.py --dry-run
```

```bash
python3 -I scripts/verify_daytona16.py
```

```bash
scripts/replay_daytona16.py --dry-run
```

Each one cycles realistic states 3 seconds apart (`DELAY=5` to slow down), including a too-long name,
refused updates and a DATA DELAYED hold. It reads the values back over the API, checks the editor log and
prints `PASS` or `FAILED`. Each graphic's doc has a "What you should see" table for the viewport and log.
Those tests read values, not pixels; `test_textpixels.sh` is the one that renders a frame through
`ProgramCamera` and fails if any on-air string is drawn as a solid block or not at all, or if letters of the
ticker's crawl overlap (frame saved to
`Saved/CCChecks/program.png`).

## Demo

Five videos, one per sport plus the full run ([docs/DEMO.md](docs/DEMO.md)). Start a screen recording of the
viewport, keep the editor in front and leave the Mac alone while it runs (a covered or busy editor drops frames and
runs long), then:

```bash
scripts/demo.sh
```

Each Classic opens with its title slate, crawls that date's ON THIS DAY news and replays at its own speed (table
below). Key moments are held 6 s with a slow camera push-in, and every graphic stays on air 6 s or more. CLEAR
(`scripts/clear_all.sh`, about 4 s) runs at the start, between Classics and at the end, each time with an
empty-frame check. Every segment ends on a **checkpoint**, a frame check of its final state
(`scripts/check_frame.sh`, saved to `Saved/CCChecks/demo-<name>.png`). The run stops at the first refused call,
failed ground-truth check, refused camera cue, failed push-in peak frame or failed checkpoint. `COUNTDOWN=0` skips
the 3-second countdown.

### Time budgets

`scripts/demo.sh` runs 11:11 from "starting in" to "Done" (`DEMO_TOTAL=671`). Each segment has a replay speed and
a time budget (`seg_pace` in `scripts/demo_lib.sh`): it holds its final state until the budget is up (6 s at
least), and the end slate (every credit in full, 7 s at least) takes up what is left. The sport videos use the same
segments with the same pacing.

| Segment | Replay speed | Budget | Used in the timed run |
|---|---|---|---|
| Game 7 | 20x | 97 s | 96.5 s |
| Kobe's 81 | 4x (shot by shot) | 78 s | 71.1 s |
| Rams–Chiefs | 10x | 57 s | 49.9 s |
| Super Bowl LI (Brady) | 20x | 96 s | 99.7 s |
| World Series Game 1 | 10x | 88 s | 81.4 s |
| Ohtani, NLCS Game 4 | 20x | 112 s | 102.8 s |
| Daytona 500 | 10x | 63 s | 57.4 s |

### `scripts/demo.sh` (11:14 in the timed run, target 11:11 ±5 s)

Timed live run, 2026-12-13, editor in front: every ground-truth check, camera cue, push-in peak frame (13) and
checkpoint passed, and no text was drawn outside its plate.

| Time | On screen |
|---|---|
| 0:00 | Countdown, then CLEAR (empty frame) |
| 0:09 | **Game 7**: title slate, ON THIS DAY, the 4th at 20x; THE BLOCK and THE SHOT with push-ins; the last-5:00 shot chart built up to THE SHOT; FINAL 93–89 at 1:40 |
| 1:52 | CLEAR |
| 1:58 | **Kobe's 81**: slate, shot chart from the 3rd, his last shots, final line, camera orbit |
| 3:17 | CLEAR |
| 3:23 | **Rams 54, Chiefs 51** from Q4 2:55 at 10x; FINAL and the QB duel at 3:56 |
| 4:20 | CLEAR |
| 4:26 | **Super Bowl LI** from two minutes before the tying catch, at 20x; the 2-pt catch and the OT touchdown with push-ins; FINAL/OT and White's line at 6:00 |
| 6:12 | CLEAR |
| 6:18 | **World Series Game 1**, bottom of the 10th at 10x; Freeman's slam with a push-in; the spray chart at 7:29, then by hit type |
| 7:46 | CLEAR |
| 7:52 | **Ohtani, NLCS Game 4** highlights at 20x: three home runs, the 10th strikeout, his exit, five push-ins; FINAL and his two-way line at 9:33 |
| 9:45 | CLEAR |
| 9:51 | **Daytona 500**, the last lap at 10x: leader tower, the photo finish (0.010 SECONDS) with a push-in at 10:44 |
| 10:54 | CLEAR |
| 11:01 | End slate: DATA CREDITS, every credit line in full |
| 11:14 | CLEAR; done |

### The four sport videos

Same segments and pacing as above. Lengths worked out from the timed run's segment times (countdown, CLEARs, a
7 s end slate): `scripts/demo_basketball.sh` (Game 7, Kobe) about 3:36, `scripts/demo_football.sh` (Rams–Chiefs,
Super Bowl LI) about 3:17, `scripts/demo_baseball.sh` (World Series, Ohtani) about 3:56, `scripts/demo_racing.sh`
(Daytona) about 1:33.

### Text fit

`scripts/check_text_fit.sh` runs the whole demo once at 20x with short holds (`FIT_PASS=1`; a failed check doesn't
stop it) and lists every text the editor found outside its own plate: each graphic checks its visible texts once
per settled on-air state and logs `TEXTFIT|graphic|part|text|left/top/right/bottom px`. The ticker's crawl is
exempt. The audit also runs during every demo; the timed run logged none.

## Data

- **ON THIS DAY:** `data/on_this_day.json`, that day's news for each Classic's date from Wikipedia's
  Current events portal (one fixed revision per day, CC BY-SA 4.0), each headline with its stored source text;
  the credit crawls after the last item. See [docs/ON_THIS_DAY.md](docs/ON_THIS_DAY.md).
- **2016 NBA Finals Game 7:** `data/classics/nba_finals_2016_g7.json`, facts only (each with its quote) from
  Wikipedia's "2016 NBA Finals" (oldid 1389066607) and "The Block (basketball)" (oldid 1389078916),
  CC BY-SA 4.0; the credit is on the opener lower third. No play-by-play: NBA.com's terms bar archived
  play-by-play use of its stats. See [docs/G7.md](docs/G7.md#data).
- **Test-only values:** the score bug, lower third and stat card tests use made-up HAWKS / COMETS data, and
  each test marks its limit cases (long names, bad rows) as test text.
- **Kobe's 81:** read in place from the web app's `kobe81.json` and never copied here. It comes from ESPN's
  play-by-play, under Disney's terms of use, for personal, non-commercial use: see
  [docs/SHOTCHART.md](docs/SHOTCHART.md#data-where-it-comes-from).
- **Rams 54, Chiefs 51 (2018):** `data/classics/rams_chiefs_2018.json`, a processed timeline of this one game
  from nflverse's 2018 play-by-play and roster (raw files not in the repo; their SHA-256, URLs and the retrieval
  date are in the JSON). Licence: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Credit:
  **Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0.** Changed: only this game, only the
  fields the graphics use, full names from the roster, a derived clock after each play; team codes are mapped
  for display only (`data/onair_codes.json`: LA → LAR). nflverse notes that NFL data belong to their
  respective owners and are governed by their terms of use, so this is for a personal, non-commercial demo.
  **On air**, the same credit line is at the bottom of the pass chart and the QB duel, and both refuse an
  update without it; one of them is on air whenever the game is (the bug has no room for it).
- **2024 World Series Game 1:** `data/classics/ws_2024_g1.json`, a processed timeline of this one game from
  Retrosheet's 2024 post-season event file, built by `scripts/build_ws_g1.py` and checked by
  `scripts/verify_ws_g1.py` (raw file not in the repo; its SHA-256, URL and the retrieval date are in the JSON).
  Retrosheet's notice:

  > **The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested
  > parties may contact Retrosheet at "www.retrosheet.org".**

  Changed: only this game; outs, runners, score and the count before each pitch replayed from the events;
  trajectory and fielding zone split out of the event text; team codes mapped for display only (LAN → LAD,
  NYA → NYY). Retrosheet records results, not measurements: no pitch speed, type or location and no hit
  coordinates or distance, so none are shown. (Baseball Savant's Statcast data wasn't used: MLB's terms of use
  don't allow reproducing or displaying it, or collecting it with scripts, without MLB's written permission.)
  **On air**, the notice is in full at the bottom of the spray chart and of the pitch sequence card, and both
  refuse an update without it; the bug has no room for it. Spray chart spots are the centres of Retrosheet's
  hit-location zones on a generic field, not measured spots.
- **2016 Daytona 500:** `data/classics/daytona500_2016.json`, the results of this one race from Wikipedia's
  article "2016 Daytona 500" at revision 1389080120, built by `scripts/build_daytona16.py` and checked by
  `scripts/verify_daytona16.py` (raw wikitext not in the repo; its SHA-256, URL and the retrieval date are in the
  JSON). Licence: [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/), so this processed file is CC
  BY-SA 4.0 too. Credit: **Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0.** Changed: only the fields the
  graphics use, wiki markup removed, laps led per driver summed from the lap-leader table (checked against the
  article's laps-led table). The article has the finishing order, laps completed, the leader of every lap, lead
  changes, cautions and the 0.010 s margin; it has **no running order by lap, no gaps behind second, no reason a
  car stopped**, so there is no lap chart and none of those are shown. (Lap-by-lap data from Racing-Reference or
  NASCAR wasn't used: both refuse automated reads, so their terms couldn't be confirmed.)
- **Super Bowl LI (2017):** `data/classics/super_bowl_51.json`, a processed timeline of this one game from
  nflverse's 2016 play-by-play and roster (game `2016_21_NE_ATL`), built by `scripts/build_sb51.py` and checked
  by `scripts/verify_sb51.py` against every ground-truth number (raw files not in the repo; SHA-256, URLs and
  retrieval date in the JSON). Licence CC BY 4.0, credit as for Rams–Chiefs: **Play-by-play data: nflverse
  (nflverse-data / nflfastR), CC BY 4.0**, on air on the opener lower third, the pass chart and the QB line card.
  Changed as for Rams–Chiefs, plus: spikes kept as incomplete pass attempts (official stats count them, so
  Ryan is 17/23). The "first Super Bowl decided in overtime" fact, which play-by-play can't show, is quoted from
  Wikipedia's "Super Bowl LI" at revision 1391201419 (CC BY-SA 4.0), credited on its lower third.
- **2025 NLCS Game 4:** `data/classics/nlcs_2025_g4.json`, from Retrosheet's 2025 post-season event file
  (`2025NLCS.EVE`, game LAN202510170), built by `scripts/build_nlcs_g4.py` with the same parser and checks as the
  World Series game, and checked by `scripts/verify_nlcs_g4.py`. Retrosheet's notice (above) is in full on the
  pitch card and the spray chart. Innings pitched are settled from the data: **6.0** (18 outs; he faced two
  batters in the 7th without an out). The four-game sweep, NLCS MVP and "first pitcher in history" with 10
  strikeouts and three home runs aren't in one game's events: they're quoted from Wikipedia's "2025 National
  League Championship Series" (revision 1388951658) and "Shohei Ohtani" (revision 1388975095), CC BY-SA 4.0,
  credited on their lower thirds.
- **Backgrounds:** `data/backgrounds/`, two or three looping clips per Classic from Wikimedia Commons (its venue
  from the air, then its city's skyline or another view of the venue), each recorded in `data/backgrounds.json`
  with its Commons page, file revision, author, licence and the original's SHA-1. `scripts/backgrounds.py check`
  refuses any licence but public domain, CC0, CC BY or CC BY-SA, a clip of 50 MB or more, or a Classic with fewer
  than two or more than three. Built by `scripts/build_backgrounds.py`: video cut to seconds without people, cabin
  or signs, or a photo given a slow push and pan; blurred, darkened to 0.47 of the source and to half that again
  behind the left panel, the right card and the bottom band; H.264, played forward then backward. No players or
  identifiable people, no team, league or sponsor logos or signs in frame. **On air** the clip is locked to the
  camera and fills the 16:9 frame; a Classic's clips crossfade every 25 s, and "Video/Photo: <author>, Wikimedia
  Commons, <licence>" is in the credit strip whenever its clip is on screen (both during a crossfade), on the
  Classic's title slate, and on the end slate. Credits:

  | Classic | Clip (Commons file) | Author | Licence |
  |---|---|---|---|
  | 2016 NBA Finals Game 7 | Oracle Arena (renamed Oakland Arena in 2019), Oakland (photo, pushed; [File:Oakland Arena.jpg](https://commons.wikimedia.org/wiki/File:Oakland_Arena.jpg)) | Quintin Soloviev | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0) |
  |  | Downtown Oakland's skyline (photo, pushed; [File:Oakland, CA skyline banner (2025).jpg](https://commons.wikimedia.org/wiki/File:Oakland,_CA_skyline_banner_(2025).jpg)) | Ligocsicnarf89 | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0) |
  |  | Downtown Oakland over Lake Merritt (photo, pushed; [File:Oakland Skyline - Lake Merritt.jpg](https://commons.wikimedia.org/wiki/File:Oakland_Skyline_-_Lake_Merritt.jpg)) | Daniel Ramirez | [CC BY 2.0](https://creativecommons.org/licenses/by/2.0) |
  | Kobe's 81 | Downtown Los Angeles from a drone (video, s 128-146; [File:Aerial views in the morning of Downtown Los Angeles, California, USA.webm](https://commons.wikimedia.org/wiki/File:Aerial_views_in_the_morning_of_Downtown_Los_Angeles,_California,_USA.webm)) | the Dronalist | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0) |
  |  | Downtown Los Angeles from Griffith Observatory (photo, pushed; [File:Los Angeles skyline from Griffith Observatory.jpg](https://commons.wikimedia.org/wiki/File:Los_Angeles_skyline_from_Griffith_Observatory.jpg)) | Prymden | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0) |
  | Rams 54, Chiefs 51 | Downtown Los Angeles from a drone (video, s 30-52; [File:Aerial views in the morning of Downtown Los Angeles, California, USA.webm](https://commons.wikimedia.org/wiki/File:Aerial_views_in_the_morning_of_Downtown_Los_Angeles,_California,_USA.webm)) | the Dronalist | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0) |
  |  | Los Angeles Memorial Coliseum from the air, 1987 (photo, pushed; [File:Aerial view of Los Angeles Memorial Coliseum, 1987.jpg](https://commons.wikimedia.org/wiki/File:Aerial_view_of_Los_Angeles_Memorial_Coliseum,_1987.jpg)) | Thomas Kelsey, Los Angeles Times | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0) |
  |  | Downtown Los Angeles from Griffith Observatory (photo, pushed; [File:Griffith Observatory Views, Downtown Los Angeles - 54084191764.jpg](https://commons.wikimedia.org/wiki/File:Griffith_Observatory_Views,_Downtown_Los_Angeles_-_54084191764.jpg)) | The Fun Chronicles | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0) |
  | Super Bowl LI | Downtown Houston from the air (2014) (photo, pushed; [File:Aerial views of the Houston, Texas, 28005u.jpg](https://commons.wikimedia.org/wiki/File:Aerial_views_of_the_Houston,_Texas,_28005u.jpg)) | Carol M. Highsmith | Public domain |
  |  | Downtown Houston over Buffalo Bayou (photo, pushed; [File:Houston Texas Skyline and the Buffalo Bayou (54182707440).jpg](https://commons.wikimedia.org/wiki/File:Houston_Texas_Skyline_and_the_Buffalo_Bayou_(54182707440).jpg)) | Tony Webster | [CC BY 2.0](https://creativecommons.org/licenses/by/2.0) |
  | World Series Game 1 | Dodger Stadium, Los Angeles (photo, pushed; [File:Aerial view of Dodger Stadium, April 2024.JPG](https://commons.wikimedia.org/wiki/File:Aerial_view_of_Dodger_Stadium,_April_2024.JPG)) | Pi.1415926535 | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0) |
  |  | Dodger Stadium in Chavez Ravine from the air (photo, pushed; [File:Dodger Stadium, also sometimes called Chavez Ravine, is a stadium in Los Angeles, California LCCN2013632695.tif](https://commons.wikimedia.org/wiki/File:Dodger_Stadium,_also_sometimes_called_Chavez_Ravine,_is_a_stadium_in_Los_Angeles,_California_LCCN2013632695.tif)) | Carol M. Highsmith | Public domain |
  |  | Los Angeles from Griffith Observatory (photo, pushed; [File:Skyline of Los Angeles from Griffith Observatory dllu.jpg](https://commons.wikimedia.org/wiki/File:Skyline_of_Los_Angeles_from_Griffith_Observatory_dllu.jpg)) | Daniel L. Lu | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0) |
  | NLCS Game 4 | Dodger Stadium, Los Angeles (photo, pushed; [File:Aerial view of Dodger Stadium, April 2024.JPG](https://commons.wikimedia.org/wiki/File:Aerial_view_of_Dodger_Stadium,_April_2024.JPG)) | Pi.1415926535 | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0) |
  |  | Dodger Stadium in Chavez Ravine from the air (photo, pushed; [File:Dodger Stadium, also sometimes called Chavez Ravine, is a stadium in Los Angeles, California LCCN2013632695.tif](https://commons.wikimedia.org/wiki/File:Dodger_Stadium,_also_sometimes_called_Chavez_Ravine,_is_a_stadium_in_Los_Angeles,_California_LCCN2013632695.tif)) | Carol M. Highsmith | Public domain |
  | 2016 Daytona 500 | Daytona International Speedway from the air (video, s 26-33.5; [File:Blimp over DIS.webm](https://commons.wikimedia.org/wiki/File:Blimp_over_DIS.webm)) | Tom Williams | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0) |
  |  | Daytona International Speedway and the airport beside it, straight down from the blimp (video, s 38.5-43.75; [File:Blimp over DIS.webm](https://commons.wikimedia.org/wiki/File:Blimp_over_DIS.webm)) | Tom Williams | [CC BY 3.0](https://creativecommons.org/licenses/by/3.0) |

  The CC BY-SA files as changed here (cut, scaled, blurred, darkened) are shared under the same licence.
  `BACKGROUND=0 scripts/demo.sh` runs on plain black, for overlays and keying.
- **No logos.** No league, team or network logos anywhere; names are plain text.

## Security choices

- **Localhost only.** The Remote Control HTTP API (30010), WebSocket (30020) and web app (30000) are bound to `127.0.0.1`. Check with `lsof -nP -iTCP -sTCP:LISTEN | grep -E ':(30000|30010|30020)'`.
- **Function allowlist.** `/remote/object/call` is allowed only for the functions listed in [docs/GRAPHICS.md](docs/GRAPHICS.md#remote-control-allowlist), per class, through Custom Allowed Remote Function Calls.
- **Allow Any Remote Function Call stays off.** The API's allowed origin is `*`, so with it on, any web page in a local browser could call any engine function.
- **Refused-call test.** Calling a function that isn't allowed, such as `ApplyDataFromDetails`, returns HTTP 400 ("unavailable remotely").
- **No credentials** are stored in the repo or the scripts. Unreal's own per-user settings under `Saved/` are git-ignored.

## Known limits

- **Offline fonts only.** Text Render components can't draw Runtime fonts, so a plain imported TTF shows nothing.
- **Exposure can shift colours.** Unlit stops lighting from changing them, but auto exposure and tonemapping still apply. Use manual exposure for exact on-air colours.
- **The object path is tied to the actor.** `/Game/Main.Main:PersistentLevel.CCScoreBug_1` changes if the actor is re-placed; run `scripts/rc_scorebug.sh describe` to check it. The other scripts look for `<Class>`, `<Class>_0` … `_9`, or `OBJECT_PATH`. Calls target the editor world, not Play-In-Editor.
- **Unreal rewrites `Config/DefaultEngine.ini` on launch** (it adds an Android File Server token). Don't commit that change: `git checkout -- Config/DefaultEngine.ini`.
- **No undo, and calls aren't saved.** Remote calls aren't recorded for undo, and values sent at runtime aren't saved unless the level is saved.
- **Name length is measured in characters.** It doesn't account for how wide the letters are.
- **The API has no authentication.** It relies on the localhost binding and the allowlist.
