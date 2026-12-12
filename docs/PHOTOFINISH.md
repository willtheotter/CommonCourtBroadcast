# CC Photo Finish (C++)

A photo finish card built entirely in code (`ACCPhotoFinish`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)).
Card slot. Driven over Remote Control on `127.0.0.1:30010`. First used for the Classic **2016 Daytona 500**: Denny
Hamlin over Martin Truex Jr. by 0.010 s, the closest finish in the race's history.

```
                                                ┌──────────┐
                                                │  REPLAY  │   tag above the card when Tag is set
┌───────────────────────────────────────────────┴──────────┤
│ PHOTO FINISH                        DAYTONA 500 · FINAL   │   kicker (DATA DELAYED replaces it), title
│███████████████████  0.010 SECONDS  ██████████████████████│   the margin exactly as sent, never rounded
│┌────────────────────────────────────────────────────────┐│
││  1  [11]  DENNY HAMLIN               WINNER     95 LED  ││   the winner outlined
│└────────────────────────────────────────────────────────┘│
│   2  [78]  MARTIN TRUEX JR.           +0.010      2 LED   │   second place's gap = the margin
│   3  [18]  KYLE BUSCH                            19 LED   │   no gap in the data: blank
│   4   [4]  KEVIN HARVICK                          0 LED   │
│ ───────────────────────────────────────────────────────── │
│ HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES               │   built by the card from row 1 and the counts
│ Gaps behind second aren't in the data.                    │   shown when a row below P1 has no gap
│ Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0     │   credit (required)
└───────────────────────────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCPhotoFinish.h/.cpp`
- **Box:** 640×500 plus the REPLAY tag above it (canvas 640×564), **card slot**: the QB duel's spot.
- **The margin** is a string, drawn exactly as sent (`0.010`, not `0.01`, never `0.00`); a margin of 0 is refused,
  so the card can never show a tie. Second place's gap must be the same string.
- **Gaps for 3rd and 4th** are drawn only if sent; this race's data has none (only the 1st-2nd margin), so they're
  blank and the note says why.
- **Laps led** per driver, and the stat line (last name of the winner, laps led of the distance, lead changes).
- **Car numbers** plain text on a neutral plate; no team colours, no logos.
- **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED, updates are held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdatePhotoFinish` | `Title`, `Margin` (`"0.010"`), `Rows` (2-4 of `pos\|car\|driver\|gap\|laps_led`), `Laps`, `LeadChanges`, `Tag`, `Credit` | One atomic update. **Refused** (logged, nothing changes) if: title or credit empty; margin not digits.digits above 0; Laps not 1-999 or LeadChanges < 0; not 2-4 rows; positions not 1..N; a car number not 1-3 digits or repeated; a driver empty; laps led not 0-Laps, or adding up past Laps; the winner has a gap; second place's gap empty or not the margin as sent; gaps decrease down the order. Driver names trim at a word boundary (22), with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownTitle`, `ShownMargin` (`0.010 SECONDS`), `ShownRows`
(`pos|car|DRIVER|gap text|laps led`), `ShownStat`, `ShownNote`, `ShownTag`, `ShownCredit`; `MarginValue`, `RowsValue`;
`bOnAir`, `bDataDelayed`, `Slot`, `CanvasRect`, `bInTitleSafe`, `LastTakeIn`.

From the processed results (`data/classics/daytona500_2016.json`):

```bash
scripts/rc_photofinish.sh state
```

```bash
scripts/rc_photofinish.sh state --top 2
```

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Photo Finish**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1008, Y 100, Z -323`, **Rotation** `X 0, Y 0, Z -90` (check the Z
   rotation: at 0 the card is edge-on, and the test fails on its canvas rect). It shares the card slot with the
   QB duel and the pitch card, so only one card is ever on air.
3. **File → Save Current Level**.

**2. Allowlist** (already in `Config/DefaultRemoteControl.ini`; check after restarting the editor):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCPhotoFinish` | `UpdatePhotoFinish` |
| `/Script/CommonCourtBroadcast.CCPhotoFinish` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCPhotoFinish` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCPhotoFinish` | `TakeOut` |

## Test

```bash
scripts/test_photofinish.sh
```

Eight states, 3 s apart (`DELAY=5` to slow down), from the race except the marked test text. It reads values back,
checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCPhotoFinish`) |
|---|---|---|
| 1 | Card slides up with the REPLAY tag: **0.010 SECONDS**; Hamlin **WINNER** 95 LED (outlined), Truex **+0.010** 2 LED, Busch 19 LED and Harvick 0 LED with no gap; **HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES**; the note | TakeOut / TakeIn |
| 2 | Only Hamlin and Truex; no note | none |
| 3 | Amber top edge, kicker **DATA DELAYED**; still two rows | `UpdatePhotoFinish received while data is delayed…` |
| 4 | Four rows again | none |
| 5 | Nothing changes | refusals: `Margin "0.000"…`, `…is not the margin "0.01" as sent`, `Margin "abc"…`, `gaps can't decrease…`, `the winner has no gap`, `laps led add up to 316…`, `5 rows…`, `car number "18"…`, `Credit is empty…` |
| 6 | Busch **+0.500**, Harvick **+0.900** (test text, made-up values); no note | none |
| 7 | A long winner's name (test text), trimmed; **WORTHINGTON LED 95 OF 200 LAPS** | `Driver "Alexander Christopher Worthington" is 33 characters; trimmed…` |
| 8 | The finish; slides out, then up again | TakeOut / TakeIn |

## Data

Wikipedia's "2016 Daytona 500" (revision 1389080120), CC BY-SA 4.0. The margin is the article's "0.010 seconds"
(its statistics write "0.01 seconds": the same number; the processed file keeps 0.010 and the build checks they
agree). Gaps for 3rd and 4th aren't in the source, so they aren't shown. `scripts/verify_daytona16.py` checks the
ground truth.
