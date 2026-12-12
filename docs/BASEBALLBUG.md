# CC Baseball Bug (C++)

A baseball score bug built entirely in code (`ACCBaseballBug`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
on the football bug's frame (the 760×72 row and a 38 strip) with the game situation where the clock was. Driven
over Remote Control on `127.0.0.1:30010`. First used for the Classic **2024 World Series Game 1** (Dodgers 6,
Yankees 3, 10 innings).

```
┌─┬──────────────┬────┬┬─┬──────────────┬────┬──────────┬───────────┐
│▌│ NYY          │  3 ││▌│ LAD          │  2 │  ▼ 10    │     ◆     │  72: stripe, name, runs,
│ │              │    ││ │              │    │          │   ◆   ◆   │      inning, bases
├─┴──────────────┴────┴┴─┴──────────────┴────┴──────────┴──┬────────┤
│ 0-0   ■ ■ □  2 OUTS                                       │ REPLAY │  38: count, outs, tag
└──────────────────────────────────────────────────────────┴────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCBaseballBug.h/.cpp`
- **Box:** 760×110, **bug slot** (with the score bug and the football bug: taking one in takes the other out).
- **Team cells:** as the football bug: 10 px stripe (neutral when no colour is given), name 32, runs 46 in a
  96 px darker box.
- **Inning:** an accent **arrow** that points **up for the top** and **down for the bottom**, and the number (38).
  The arrow is a turned square with half of it covered, so it reads as a triangle.
- **Bases:** three diamonds as seen from home plate (second at the top, first on the right). An **occupied base
  is a filled accent diamond**; an empty one is a dim outline. Shape, not only colour.
- **Count:** balls-strikes before the next pitch (`1-2`), 26.
- **Outs:** three squares, **filled for each out**, outlines for the rest, and the number spelled out (`2 OUTS`).
- **Status** (`FINAL`, `FINAL/10`): takes the inning's place; the count, outs and bases are hidden.
- **Tag** block in accent on the right of the strip (`REPLAY` for a past game; empty for none).
- **Take in / out:** wipe and slide up, 0.4 s.
- **DATA DELAYED:** amber top edge, caption in the strip, count and outs dimmed (a frozen count that looks live
  is what viewers notice); updates are held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateBaseballBug` | `AwayName`, `AwayRuns`, `AwayColor`, `HomeName`, `HomeRuns`, `HomeColor`, `Inning` (int), `Half` (`top`/`bottom`), `Status`, `Outs` (int), `Balls` (int), `Strikes` (int), `bOnFirst`, `bOnSecond`, `bOnThird` (bool), `Tag` | One atomic update. **Refused** (logged, nothing changes) if a name is empty, runs aren't a whole number 0–99 (empty is fine before the first pitch), `Inning` isn't 0–99, an inning has no `Half`, `Outs` isn't 0–2 (after the third out, send the next half inning), or the count isn't balls 0–3, strikes 0–2. Names over 12 characters are **trimmed with a warning** at the last word boundary that fits (`NEW YORK YANKEES` → `NEW YORK`; a hard cut only for one long word); status over 10 and tag over 10 are cut at the limit, with a warning. A colour that isn't `#RRGGBB` falls back to neutral with a warning. `Inning` 0 = no inning. |
| `SetDataDelayed` | `bDelayed` | `true`: caption, amber edge, dim count, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownAway`, `ShownAwayRuns`, `ShownHome`, `ShownHomeRuns`, `ShownAwayStripe`,
`ShownHomeStripe`, `ShownInningLine` (`TOP 10`, `BOT 10` or the status), `ShownCount` (`1-2`), `ShownOuts`
(`2 OUTS`), `ShownBases` (occupied bases: `1,2,3`, `2`, or empty), `ShownTag`; the latest received `…Value`s;
`bOnAir`, `bDataDelayed`, `Slot`, `CanvasRect`, `bInTitleSafe`, `LastTakeIn`.

Any moment of the game, from the processed timeline (`data/classics/ws_2024_g1.json`):

```bash
scripts/rc_baseballbug.sh state --before "Freddie Freeman"
```

```bash
scripts/rc_baseballbug.sh state --after "Giancarlo Stanton" --inning 6
```

`--first-pitch`, `--before PLAYER` (just before the pitch that decides his plate appearance: count, outs,
runners and score then), `--after PLAYER` (right after it), `--inning N` to pick one of his plate appearances,
`--final`. `scripts/ws_g1.py events` lists them all. After a third out the bug shows the next half inning; the
final is `FINAL/10` (innings played, from the data). Team names are the data's codes as plain text, mapped by
`data/onair_codes.json` (`NYA` → `NYY`, `LAN` → `LAD`; the data keeps its own). No colours: the data has none.
Every moment carries the tag `REPLAY`.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Baseball Bug**, drag it into the viewport.
2. **Details → Transform**: **Location** `X 20, Y 100, Z 38`, **Rotation** `X 0, Y 0, Z -90`: canvas 96, 54, the
   football bug's spot (same size). They share the bug slot, so only one is ever on air.
3. **File → Save Current Level**. It's usually named `CCBaseballBug_0` or `_1` (the scripts find it, or set
   `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)).
`Config/DefaultRemoteControl.ini` already has them; check they're listed after restarting the editor:

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCBaseballBug` | `UpdateBaseballBug` |
| `/Script/CommonCourtBroadcast.CCBaseballBug` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCBaseballBug` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCBaseballBug` | `TakeOut` |

## Test

```bash
scripts/test_baseballbug.sh
```

Twelve states, 3 s apart (`DELAY=5` to slow down), all but the limit cases taken from the game. It reads values
back, checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCBaseballBug`) |
|---|---|---|
| 1 | Bug slides out, then up: NYY 0, LAD 0, **▲ 1**, empty bases, **0-0**, three outline squares, **0 OUTS**, REPLAY | TakeOut / TakeIn (takes another bug out if one was on) |
| 2 | **▲ 6**, LAD 1, **1-2**, one filled square, **1 OUT**, **first base filled** | none |
| 3 | **NYY 2**, bases empty, **0-0** | none |
| 4 | **▲ 10**, 2–2, **2-2** count, 1 OUT, **first and third filled** | none |
| 5 | Arrow turns **down: ▼ 10**, NYY 3, LAD 2, 0 OUTS, bases empty | none |
| 6 | **Bases loaded**, **2 OUTS**, 0-0 | none |
| 7 | Amber top edge, **DATA DELAYED** in the strip, count and outs dimmed; still LAD **2**, bases loaded | `UpdateBaseballBug received while data is delayed…` |
| 8 | **FINAL/10**, NYY 3, **LAD 6**; arrow, bases, count and outs gone | none |
| 9 | **NEW YORK** and **LOS ANGELES** (cut at a word boundary), narrowed to fit; then NYY and **WASHINGTONIA** (one long word: cut hard) | Three warnings: `AwayName "NEW YORK YANKEES" is 16 characters; trimmed to "NEW YORK"…`, `HomeName "LOS ANGELES DODGERS"…`, `HomeName "WASHINGTONIANS"…` |
| 10 | Nothing changes (NYY, WASHINGTONIA) | Eight warnings: `UpdateBaseballBug refused: Outs 3…`, `…count 4-0…`, `…count 0-3…`, `…Half "middle"…`, `…Inning 100…`, `…runs "1O"…`, `…runs "100"…`, `…HomeName is empty…` |
| 11 | REPLAY block disappears, then **FINAL/10**, NYY 3, LAD 6, REPLAY back | none |
| 12 | Slides out, then up again with FINAL/10 | TakeOut / TakeIn |

## Data

The game's moments come from Retrosheet's event file; source, notice, retrieval date and the raw files' SHA-256
are in `data/classics/ws_2024_g1.json`, and `scripts/verify_ws_g1.py` checks the ground truth from it. Retrosheet's
notice: *The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested
parties may contact Retrosheet at "www.retrosheet.org".* The bug has no room for it; the cards that go with it
carry it on air (steps 2 and 3).
