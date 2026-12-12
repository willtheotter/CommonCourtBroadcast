# CC Football Bug (C++)

A football score bug built entirely in code (`ACCFootballBug`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
after the web app's `score-bug` template (the 760×72 row) with a situation strip under it. Driven over Remote
Control on `127.0.0.1:30010`. First used for the Classic **Rams 54, Chiefs 51** (Mon Nov 19, 2018).

```
┌─┬──────────────┬────┬┬─┬──────────────┬────┬──────────────────┐
│▌│ KC           │ 51 ││▌│ LAR        ◆ │ 47 │   4TH   1:56      │  72: stripe, name, possession, score, clock
├─┴──────────────┴────┴┴─┴──────────────┴────┴─────────┬────────┤
│ 1ST & 10                                             │ REPLAY │  38: down & distance, tag
└──────────────────────────────────────────────────────┴────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCFootballBug.h/.cpp`
- **Box:** 760×110, **bug slot** (as the basketball score bug: taking one in takes the other out).
- **Team cells:** 250 wide: a 10 px colour stripe (neutral when no colour is given), name 32 (letter spacing 2,
  narrowed to fit), score 46 in a 96 px darker box. As the web.
- **Possession:** a **diamond** (a shape, not only a colour) right after the name of the team with the ball.
  None on kickoffs, extra points and breaks.
- **Clock corner:** quarter 28 (dim) and clock 42, or a status (`HALF`, `FINAL`) when there's no clock.
- **Strip:** down & distance 24 (`3RD & 9`, `1ST & GOAL`); on the right a **tag** block in accent
  (`REPLAY` for a past game; empty for none).
- **Take in / out:** wipe and slide up, 0.4 s (web: slide-up, 400 ms).
- **DATA DELAYED:** amber top edge, caption above the clock, clock dimmed (a frozen clock that looks live is
  what viewers notice); updates are held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateFootballBug` | `AwayName`, `AwayScore`, `AwayColor`, `HomeName`, `HomeScore`, `HomeColor`, `Quarter`, `Clock`, `Status`, `Down` (int), `Distance` (int), `bGoalToGo` (bool), `Possession` (`away`/`home`/empty), `Tag` | One atomic update. **Refused** (logged, nothing changes) if a name is empty, a score isn't a whole number 0–999 (empty is fine before kickoff), `Down` isn't 0–4, a down has no distance (1–99) and isn't goal to go, or `Possession` is anything else. Names over 12 characters (cut at the last word boundary that fits, else a hard cut), quarter over 6, clock over 5, status over 12, tag over 10 are **trimmed with a warning**. A colour that isn't `#RRGGBB` falls back to neutral with a warning. `Down` 0 = no down shown. |
| `SetDataDelayed` | `bDelayed` | `true`: caption, amber edge, dim clock, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownAway`, `ShownAwayScore`, `ShownHome`, `ShownHomeScore`,
`ShownAwayStripe`, `ShownHomeStripe`, `ShownClockLine` (`4TH 1:56` or `FINAL`), `ShownDownDistance`,
`ShownPossession`, `ShownTag`; the latest received `…Value`s; `bOnAir`, `bDataDelayed`, `Slot`, `CanvasRect`,
`bInTitleSafe`, `LastTakeIn`.

Any moment of the game, from the processed timeline (`data/classics/rams_chiefs_2018.json`):

```bash
scripts/rc_footballbug.sh state --at 4:01:56
```

```bash
scripts/rc_footballbug.sh state --after 4:01:56
```

`--kickoff`, `--at Q:MM:SS` (at the snap, score before the play), `--after Q:MM:SS` (score and clock after it),
`--goal-to-go` (the first goal-to-go snap), `--final`. Team names are the data's codes as
plain text, mapped to on-air codes by `data/onair_codes.json` (`LA` → `LAR`; `KC` unchanged; the data keeps
`LA`; `scripts/test_onair_codes.py` checks it). No colours, since the data has none. Every moment carries the tag `REPLAY`.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Football Bug**, drag it into the viewport.
2. **Details → Transform**: **Location** `X 20, Y 100, Z 38`, **Rotation** `X 0, Y 0, Z -90`: canvas 96, 54,
   the score bug's corner (the actor's origin is the graphic's centre, and this bug is smaller). They share the bug slot, so only one is ever on air.
3. **File → Save Current Level**. It's usually named `CCFootballBug_0` or `_1` (the scripts find it, or set
   `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCFootballBug` | `UpdateFootballBug` |
| `/Script/CommonCourtBroadcast.CCFootballBug` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCFootballBug` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCFootballBug` | `TakeOut` |

## Test

```bash
scripts/test_footballbug.sh
```

Eleven states, 3 s apart (`DELAY=5` to slow down), all but the limit cases taken from the game. It reads
values back, checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCFootballBug`) |
|---|---|---|
| 1 | Bug slides out, then up: KC 0, LAR 0, **1ST 15:00**, empty strip but **REPLAY** | TakeOut / TakeIn (takes the score bug out if it was on) |
| 2 | **1ST & GOAL**, diamond after LAR, 1ST 12:06 | none |
| 3 | **3RD & 2**, diamond moves to KC; KC 7, LAR 16, 2ND 13:34 | none |
| 4 | **3RD & 9**, LAR ball, 30–30, 3RD 3:07 | none |
| 5 | KC 51, LAR 47, **4TH 1:56**, **1ST & 10**, LAR ball | none |
| 6 | Amber top edge, **DATA DELAYED** above the clock, clock dimmed; still **47** and 1:56 | `UpdateFootballBug received while data is delayed…` |
| 7 | **LAR 53**, **4TH 1:49**, empty down, no diamond | none |
| 8 | **KANSAS CITY** and **LOS ANGELES**, narrowed to fit their cells | Two warnings: `AwayName "KANSAS CITY CHIEFS" is 18 characters; trimmed…`, `HomeName "LOS ANGELES RAMS"…` |
| 9 | Nothing changes | Five warnings: `UpdateFootballBug refused: Down 5…`, `…2ND down has distance 0…`, `…Possession "both"…`, `…score "5O"…`, `…AwayName is empty…` |
| 10 | REPLAY block disappears, then **FINAL**, KC 51, LAR 54, REPLAY back | none |
| 11 | Slides out, then up again with FINAL | TakeOut / TakeIn |

## Data

The game's moments come from nflverse play-by-play (CC BY 4.0); source, licence, retrieval date and the raw
files' SHA-256 are in `data/classics/rams_chiefs_2018.json`, and `scripts/verify_rams_chiefs.py` checks the
ground truth from it. Credit: *Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0.*
