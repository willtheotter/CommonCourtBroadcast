# CC Pitch Sequence (C++)

One at-bat, pitch by pitch, built entirely in code (`ACCPitchSequence`, on `ACCGraphicBase`: see
[GRAPHICS.md](GRAPHICS.md)). Card slot. Driven over Remote Control on `127.0.0.1:30010`. First used for the Classic
**2024 World Series Game 1** (Dodgers 6, Yankees 3, 10 innings).

**No pitch locations, no speed.** The data (Retrosheet's event file) records what each pitch *was*: ball,
called strike, swinging strike, foul, in play. It has no pitch location, speed or type (and Statcast's terms don't
allow using MLB's), so the card shows the sequence and the count, never a dot in a zone or a number it would have
to make up. The **count tracker** beside the rows draws a strike-zone outline that stays empty, with the ball /
strike / out lights, the latest pitch's result and the note "Pitch locations not in the data." `ZoneMarks` reads 0
always.

```
                                                ┌──────────┐
                                                │  REPLAY  │   tag above the card (52 + 12 gap)
┌───────────────────────────────────────────────┴──────────┤
│ FREDDIE FREEMAN                              LAD  AT BAT  │   batter; DATA DELAYED replaces the kicker
│ VS NESTOR CORTES  NYY                                     │   pitcher
│ BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2             │   situation before the at-bat
│ ───────────────────────────────────────────────────────── │
│ ┌──────────────────────────┐  ┌────────┐  B ○ ○ ○        │
│ │ 1  ●  X  IN PLAY     0-0 │  │ (empty)│  S ○ ○          │   n, shape + code, what it was, count after;
│ └──────────────────────────┘  │        │  O ● ●          │   the newest pitch outlined. Right: the count
│                               └────────┘  (plate)        │   tracker (zone outline, never filled; lights
│                               LAST: IN PLAY              │   for the count after the latest pitch and the
│                               Pitch locations not in the data.   outs when the at-bat began)
│                                                           │   Rows 9-16 take the 2nd column (no tracker then)
│ HOME RUN · 4 RUNS SCORE                       COUNT 0-0   │   result (empty while the at-bat goes on)
│ □ BALL  ■ CALLED STRIKE  ◆ SWINGING  ✕ FOUL  ● IN PLAY/HBP│   legend: the same shapes
│ The information used here was obtained free of charge …   │   Retrosheet's notice, in full, two lines
│ … Retrosheet at "www.retrosheet.org".                     │
└───────────────────────────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCPitchSequence.h/.cpp`
- **Box:** 640×500 plus the REPLAY tag above it (canvas 640×564), **card slot**: the QB duel's spot.
- **Shapes, not only colours**, with the pitch's code beside each:

  | Shape | Codes (Retrosheet) | Words | Count |
  |---|---|---|---|
  | open square | `B` `I` `P` `V` | BALL, INTENTIONAL BALL, PITCHOUT, AUTOMATIC BALL | +1 ball |
  | filled square | `C` `A` `K` | CALLED STRIKE, AUTOMATIC STRIKE, STRIKE | +1 strike |
  | diamond | `S` `M` `Q` | SWINGING STRIKE, MISSED BUNT, SWINGING ON PITCHOUT | +1 strike |
  | cross | `F` `R` / `L` `T` `O` | FOUL, FOUL ON PITCHOUT / FOUL BUNT, FOUL TIP, FOUL TIP ON BUNT | `F` `R`: +1 strike below two; `L` `T` `O`: +1 strike |
  | accent disc | `X` `Y` `H` (`U`) | IN PLAY, IN PLAY ON PITCHOUT, HIT BY PITCH (UNKNOWN) | ends the at-bat |

- **Count:** after each pitch, worked out by the card itself; the sender's `Count` must match.
- **Rows:** up to 16 (two columns of 8); more are counted in the count and shown as `+n MORE`.
- **Credit:** the data's notice, in full on two lines (required).
- **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED, updates are held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdatePitchSequence` | `Batter`, `BatterTeam`, `Pitcher`, `PitcherTeam`, `Situation`, `Pitches` (array of one-letter codes), `Count` (`"b-s"` after the last pitch), `Result`, `Credit`, `Outs` (outs when the at-bat began, 0-2) | One atomic update. **Refused** (logged, nothing changes) if `Batter`, `Pitcher` or `Credit` is empty, a code is unknown, a pitch comes after the at-bat was over (ball four, strike three, in play, hit by pitch), `Count` doesn't match the pitches, or `Outs` isn't 0-2. Names trim at a word boundary (24), with a warning. `Result` empty while the at-bat goes on. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownBatter`, `ShownPitcher` (`name|team`), `ShownSituation`, `ShownPitches`
(`n|code|words|count after` each), `ShownCount`, `ShownResult`, `ShownCredit`, `MarkersBall`, `MarkersCalled`,
`MarkersSwinging`, `MarkersFoul`, `MarkersInPlay`, `RowsNotDrawn`, `ShownTracker` (`B2 S1 O2|CALLED STRIKE`: lights on
per row and the latest pitch; empty when the rows need both columns), `ShownOuts`, `ZoneMarks` (always 0); `BatterValue`, `PitcherValue`, `PitchesValue`,
`ResultValue`; `bOnAir`, `bDataDelayed`, `Slot`, `CanvasRect`, `bInTitleSafe`, `LastTakeIn`.

Any at-bat of the game, from the processed timeline (`data/classics/ws_2024_g1.json`):

```bash
scripts/rc_pitchsequence.sh state --at "Freddie Freeman" --inning 10
```

```bash
scripts/rc_pitchsequence.sh state --at "Teoscar Hernandez" --inning 7 --pitch 4
```

`--pitch N` sends only the first N pitches (no result yet), as the at-bat stood then. The situation and result lines
are built only from the play's own fields (`scripts/ws_g1.py`, `situation_text` and `result_text`): inning, outs and
bases before the play, the score, the event's kind, its fielder, its modifiers (`SF`, `SH`, `GDP`, `FO`, `FL`) and the
runs that scored.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Pitch Sequence**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1008, Y 100, Z -323`, **Rotation** `X 0, Y 0, Z -90`: canvas 1184, 156
   (with the tag), the QB duel's spot. They share the card slot, so only one card is ever on air.
3. **File → Save Current Level**.

**2. Allowlist** (already in `Config/DefaultRemoteControl.ini`; check after restarting the editor):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCPitchSequence` | `UpdatePitchSequence` |
| `/Script/CommonCourtBroadcast.CCPitchSequence` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCPitchSequence` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCPitchSequence` | `TakeOut` |

## Test

```bash
scripts/test_pitchsequence.sh
```

Ten states, 3 s apart (`DELAY=5` to slow down), from the game except the marked test text. It reads values back,
checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCPitchSequence`) |
|---|---|---|
| 1 | Card slides out, then up: **TEOSCAR HERNANDEZ** vs **GERRIT COLE  NYY**, 4 rows (■ C, ◆ S, □ B, □ B), COUNT 2-2, no result | TakeOut / TakeIn |
| 2 | 8 rows: two ✕ F rows stay 2-2, then 3-2, ● X; **SINGLE TO CF** | none |
| 3 | **AUSTIN WELLS** vs **BLAKE TREINEN  LAD**: C B F C, COUNT 1-3, **STRIKEOUT LOOKING** | none |
| 4 | Amber top edge, kicker **DATA DELAYED**; still Wells | `UpdatePitchSequence received while data is delayed…` |
| 5 | **FREDDIE FREEMAN** vs **NESTOR CORTES**, BOT 10 · 2 OUTS · BASES LOADED: one row ● X, **HOME RUN · 4 RUNS SCORE** | none |
| 6 | **MAX MUNCY**: B B H, COUNT 2-0, **HIT BY PITCH** | none |
| 7 | Nothing changes | `…pitch 1 "Z" is not a known pitch code…`, `…pitch 4 comes after the at-bat was over (2-0)…`, `…Count "3-0" doesn't match…`, `…Pitcher is empty…`, `…Credit is empty…` |
| 8 | Freeman stepping in: **NO PITCHES YET**, COUNT 0-0 | none |
| 9 | 18-pitch at-bat (test text): two columns of 8, **+2 MORE**, COUNT 0-2 | none |
| 10 | The slam; slides out, then up again | TakeOut / TakeIn |

## Data

Retrosheet's event file for the game; source, notice, retrieval date and the raw files' SHA-256 are in
`data/classics/ws_2024_g1.json`, and `scripts/verify_ws_g1.py` checks the ground truth from it. The notice is on the
card, in full: *The information used here was obtained free of charge from and is copyrighted by Retrosheet.
Interested parties may contact Retrosheet at "www.retrosheet.org".*
