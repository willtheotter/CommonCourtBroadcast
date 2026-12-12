# CC Stat Card (C++)

A comparison card built entirely in code (`ACCStatCard`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
after the web app's `stat-card` (teams) and `player-compare` (players) templates, which share one look.
Driven over Remote Control on `127.0.0.1:30010`.

```
 ┌────────────────────────────────────────────────┐
 │▌ FIRST HALF                       DATA DELAYED │  title bar 64, Panel Deep, accent stripe
 ├═══════ away colour ══════╤═════ home colour ═════┤  stripes 8
 │ HAWKS                    │                COMETS │  names 32
 │ 12-4                     │                   9-7 │  detail 18
 │         48.9      FG %       44.2               │  rows 66: value 48 | LABEL 22 | value 48
 │░░░░░░░░ 7-15 ░░░░  3PT  ░░░░ 5-18 ░░░░░░░░░░░░░░│  alternate rows Panel Alt #181B23
 │           24       REB        19                │
 └────────────────────────────────────────────────┘  640 wide; 64 + 96 + 66 per row high
```

- **Source:** `Source/CommonCourtBroadcast/CCStatCard.h/.cpp`
- **Box:** 640×500 px, actor origin at its centre. The card is anchored to the top and grows down with
  the row count (3 rows: 358 px; 5 rows: 490 px).
- **Rows:** the label column is 220 px in the middle. Away values right-align to its left edge and home
  values left-align to its right edge, so digits line up row to row. Values are 48 (Text, or Text Dim
  while delayed), labels 22 (Text Dim, spaced).
- **No winner highlighting**, as on the web: which side is "better" depends on the stat.
- **Change underline:** a value that changes on an update gets a 4 px amber underline for 0.8 s; the last
  0.2 s it shrinks toward the label column.
- **Team colours:** an 8 px stripe over each half; the neutral grey `#5A6472` when none is sent.
- **Take in / out:** staged over 0.6 s: the card grows down, the title unfolds, the stripes grow from
  the outer edges with the names, then each row 60 ms after the one above. Take out runs it backwards.
- **Player card:** the same actor. Put the player in `AwayLabel` / `HomeLabel` and the team in `AwaySub` / `HomeSub`.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateStatCard` | `Title`, `AwayLabel`, `AwaySub`, `AwayColor`, `HomeLabel`, `HomeSub`, `HomeColor` (strings), `Stats` (array of `"LABEL\|away\|home"`) | One atomic update. **Refused** (logged, nothing changes) if `Title`, `AwayLabel` or `HomeLabel` is empty, or no stat row is usable. Title is cut to 24, names to 22, details to 6, stat labels to 16 characters, with a warning. A row that isn't three filled-in parts, or has a value over 7 characters, is **dropped** with a warning; values are never cut, since a cut number would be a wrong one. Rows after the 5th are dropped with a warning; fewer than 3 warn. Colours are `#RRGGBB` / `#RGB` or `""`; an invalid one draws the neutral stripe with a warning, and one under 1.5:1 against the panel is kept with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: holds what's shown, dims the values and shows DATA DELAYED in the title bar; updates are stored. `false`: the latest update appears, with change underlines. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

```bash
scripts/rc_statcard.sh path
scripts/rc_statcard.sh update "FIRST HALF" HAWKS "12-4" "#C8102E" COMETS "9-7" "#1D428A" "FG %|48.9|44.2" "REB|22|19" "TO|6|9"
scripts/rc_statcard.sh delayed on|off
scripts/rc_statcard.sh take in|out
```

Raw request:

```bash
curl -sS -X PUT http://127.0.0.1:30010/remote/object/call -H "Content-Type: application/json" \
  --data '{"ObjectPath":"/Game/Main.Main:PersistentLevel.CCStatCard_0","FunctionName":"UpdateStatCard","Parameters":{"Title":"FIRST HALF","AwayLabel":"HAWKS","AwaySub":"12-4","AwayColor":"#C8102E","HomeLabel":"COMETS","HomeSub":"9-7","HomeColor":"#1D428A","Stats":["FG %|48.9|44.2","REB|22|19","TO|6|9"]},"GenerateTransaction":false}'
```

Read-only properties for checks: `ShownTitle`, `ShownAwayLabel`, `ShownAwaySub`, `ShownHomeLabel`,
`ShownHomeSub`, `ShownAwayStripe`, `ShownHomeStripe`, `ShownStats` (what is drawn), `StatsValue` etc.
(latest received), `LastChangedRows`, `bOnAir`, `bDataDelayed`.

## Setup (once)

**1. Place the actor** (after building and opening the project):

1. **Window → Place Actors**, search **CC Stat Card**, drag it into the viewport.
2. In **Details → Transform**, set **Location** to `X -1008, Y 100, Z -323` and **Rotation** to `X 0, Y 0, Z -90`.
   That puts it where the web's 1920×1080 canvas has it (box at 1184, 220), relative to the score bug.
3. **File → Save Current Level**.
4. It's usually named `CCStatCard_0`; the scripts find it by name (or set `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCStatCard` | `UpdateStatCard` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `TakeOut` |

## Test

With Unreal open, level `Main` loaded and the actor placed:

```bash
scripts/test_statcard.sh
```

Ten states, 3 s apart (`DELAY=5` to slow down). The teams and numbers are made-up test data. After each
state it reads values back; at the end it checks the editor log and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCStatCard`) |
|---|---|---|
| 1 | The card un-builds and vanishes; ~1 s later it builds: card grows down, **FIRST HALF**, red and navy stripes grow in from the outer edges with **HAWKS 12-4** / **COMETS 9-7**, then 4 rows one after another (FG %, 3PT, REB, TO; rows 2 and 4 banded) | none (`LogCCGraphics`: TakeOut / off air / TakeIn / on air) |
| 2 | **24** under REB (left) and **10** under TO (right) get a short amber underline that shrinks away | none |
| 3 | Away name reads **NORTHERN TERRITORY THU** (narrowed if needed to stay in its half); 4th row label **SECOND CHANCE PO** with 11 / 4 | Warnings: `AwayLabel "NORTHERN TERRITORY THUNDERBIRDS" is 31 characters; trimmed to "NORTHERN TERRITORY THU" (max 22).` and `Stat label "SECOND CHANCE POINTS" is 20 characters; trimmed to "SECOND CHANCE PO" (max 16).` |
| 4 | Away stripe almost invisible (very dark navy), home stripe grey | Warnings: `AwayColor "#1A1F2B": stripe contrast 1.14:1 against the panel is below 1.5:1…` and `HomeColor "blue" is not a hex colour (#RRGGBB); using the neutral stripe #5A6472.` |
| 5 | **THIRD QUARTER**, 5 rows: PTS, FG %, 3PT, REB, AST; card at full height | Warnings: `Stat 4 "BLK\|3" is not LABEL\|away\|home…`, `Stat 6 "FT\|12345678\|4": a value is longer than 7 characters; row dropped…`, `1 more stat row(s) sent than fit; only the first 5 are shown.` |
| 6 | Nothing changes | Warning: `UpdateStatCard refused: Title is empty; keeping the current values.` |
| 7 | **TOP SCORERS**, **NO. 23** / HAWKS vs **NO. 7** / COMETS, 3 rows (PTS 31-27, REB, AST); the card gets shorter from the bottom | none |
| 8 | **DATA DELAYED** in amber at the right of the title bar; values turn grey-blue; PTS stays **31** | `UpdateStatCard received while data is delayed…` (and `SetDataDelayed(true)`) |
| 9 | Caption goes, values white again, PTS becomes **33** with an amber underline | `SetDataDelayed(false)` |
| 10 | Staged CLEAR (rows from the bottom up, headers, title, card), then staged TAKE | TakeOut … off air, TakeIn … on air |

## Known limits

- **No rounded corners** (the web card has 6 px corners).
- **No fade**: parts unfold or grow instead (opaque materials; see [GRAPHICS.md](GRAPHICS.md#why-a-wipe-not-a-fade)).
- **Changes are matched by row position and label.** If the rows are reordered, nothing is underlined.
- **Width is measured from the font in use**; a value that still doesn't fit its half is narrowed, not cut.
