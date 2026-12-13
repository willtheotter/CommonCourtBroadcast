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

Start a screen recording of the viewport, then:

```bash
scripts/demo.sh
```

After a 3-second countdown (`COUNTDOWN=0` to skip), in about 6 minutes. It starts and ends with everything
cleared (off air, DATA DELAYED off) and clears between classics; each classic opens with a section lower third
(REPLAY); replays run at 5x; the key moments hold 7 s. A frame check runs at every **checkpoint** below
(`scripts/check_frame.sh`: exactly the expected graphics on air, every string drawn as letters, nothing of an
off-air graphic, no overlaps, no stray ink; frame saved to `Saved/CCChecks/demo-<name>.png`) and stops the demo on
a failure. Times are from a live run; replay times vary by a second or two.

| Time | On screen |
|---|---|
| 0 s | Clear all. **Checkpoint** `start`: empty frame |
| 2 s | Ticker on: **ON THIS DAY · JUNE 19, 2016**, that day's news crawling ([ON_THIS_DAY.md](docs/ON_THIS_DAY.md)); it stays on through the classic. 2016 NBA Finals Game 7 at 5x ([G7.md](docs/G7.md)): lower third **NBA FINALS GAME 7** / "CLASSIC · JUN 19, 2016 · FACTS: WIKIPEDIA, CC BY-SA 4.0", REPLAY |
| 8–14 s | Score bug: END 1ST 23–22, HALF 42–49, END 3RD 75–76 (CLE–GSW) |
| 17 s | 4TH 1:56, tied 89–89 |
| 19–26 s | **Hold**: bug 1:50; **THE BLOCK** / "LEBRON JAMES ON ANDRE IGUODALA · 1:50 · TIED 89–89" |
| 38–45 s | **Hold**: bug CLE 92, 0:53; **THE SHOT** / "KYRIE IRVING THREE OVER STEPHEN CURRY · 0:53 · CLE 92–89" |
| 48 s | **THE STOP** / "LOVE FORCES A CURRY MISS · NO GSW BASKET IN FINAL 4:39" |
| 53 s | Bug CLE 93, 10.6 |
| 56 s | FINAL 93–89; stat card (by quarter and the final, CAVALIERS 4–3, WARRIORS 3–4); **LEBRON JAMES** / "27 PTS · 11 REB · 11 AST · CLE WINS THE SERIES 4–3"; the ground-truth check |
| 61–70 s | **Hold** on FINAL and the card. **Checkpoint** `g7` (bug, card, ticker) |
| 70 s | Clear all. **Checkpoint** `clear-g7` |
| 74 s | Section lower third: **KOBE BRYANT · 81 POINTS** / "CLASSIC · LAKERS 122, RAPTORS 104 · JAN 22, 2006", REPLAY |
| 81 s | Shot chart on: Kobe's 81 at the end of the 3rd (FG 21-33), REPLAY; ticker on: **ON THIS DAY · JAN. 22, 2006** (2 items) |
| 83–105 s | Kobe's last 13 shots pop in, one every 1.8 s |
| 107–115 s | **Hold** on the final line: FG 28-46, 3PT 7-13, FT 18-20 (81 pts). **Checkpoint** `kobe` (chart, ticker) |
| 116–120 s | DATA DELAYED on the ticker and the chart (both hold what they show), then restored |
| 123 s | Clear all. **Checkpoint** `clear-basketball` |
| 127 s | Section lower third: **RAMS 54, CHIEFS 51** / "CLASSIC · NOV 19, 2018 · LOS ANGELES MEMORIAL COLISEUM", REPLAY |
| 133 s | Ticker on: **ON THIS DAY · NOV. 19, 2018**. Rams–Chiefs from Q4 2:55 at 5x: football bug, QB duel or pass chart, Conley's TD lower third, then a 7 s **hold** on Goff to Everett, 40-yd TD (lower third up), then FINAL |
| 176–185 s | **Hold** on FINAL and the QB duel's final lines. **Checkpoint** `football` (bug, QB duel, ticker) |
| 185 s | Clear all. **Checkpoint** `clear-football` |
| 189 s | Section lower third: **WORLD SERIES GAME 1** / "CLASSIC · YANKEES AT DODGERS · OCT 25, 2024", REPLAY |
| 196 s | Ticker on: **ON THIS DAY · OCT. 25, 2024**. 2024 World Series Game 1 from the bottom of the 10th at 5x: baseball bug pitch by pitch, the pitch card (Smith, Lux, Edman, Ohtani, the intentional walk to Betts), then Freeman's first pitch: a 7 s **hold** on the pitch card (HOME RUN · 4 RUNS SCORE), FINAL/10 LAD 6 NYY 3 and the "WALK-OFF GRAND SLAM" lower third, then the spray chart with the slam outlined |
| 300–309 s | **Hold** on the spray chart and FINAL/10. **Checkpoint** `baseball` (bug, spray chart, ticker) |
| 309 s | Clear all. **Checkpoint** `clear-baseball` |
| 313 s | Section lower third: **2016 DAYTONA 500** / "CLASSIC · FEB 21, 2016 · DAYTONA INTERNATIONAL SPEEDWAY", REPLAY |
| 320 s | Ticker on: **ON THIS DAY · FEB. 21, 2016**. The last lap at 5x: the leader tower (laps led, Kenseth then Hamlin outlined), "Denny Hamlin / TAKES THE LEAD · LAP 200" lower third, then the official finish on the tower (LEADER, +0.010), the photo finish card (**0.010 SECONDS**) and the tower paging through all 40 |
| 361–366 s | **Hold** on the photo finish card. **Checkpoint** `racing` (tower, photo finish, ticker) |
| 366–371 s | Clear all. **Checkpoint** `end`: empty frame. Done (6 min 11 s) |

Before anything goes on air it checks the ON THIS DAY data, runs the Game 7, Kobe, Rams–Chiefs, World Series and Daytona dry runs and checks every
graphic faces the camera; it stops at the first refused call or TakeIn, failed ground-truth check or failed
checkpoint.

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
