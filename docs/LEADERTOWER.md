# CC Leader Tower (C++)

A racing leaderboard tower built entirely in code (`ACCLeaderTower`, on `ACCGraphicBase`: see
[GRAPHICS.md](GRAPHICS.md)), in its own **tower** slot down the left side. Driven over Remote Control on
`127.0.0.1:30010`. First used for the Classic **2016 Daytona 500** (Hamlin over Truex by 0.010 s).

```
┌──────────────────────────────────────┐
│ DAYTONA 500                ┌────────┐│   title; tag plate when Tag is set (REPLAY)
│                            │ REPLAY ││
│ FINAL · RUNNING ORDER      └────────┘│   kicker; DATA DELAYED replaces it
│┌────────────────────────────────────┐│
││ 1  [11]  DENNY HAMLIN       LEADER ││   the Highlight car outlined
│└────────────────────────────────────┘│
│  2  [78]  MARTIN TRUEX JR.   +0.010  │   a gap exactly as sent
│  3  [18]  KYLE BUSCH                 │   no gap in the data: blank
│  …                                   │
│ ──────────────────────────────────── │
│ LEAD CHANGES 20          1-10 OF 40  │
│ Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0
└──────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCLeaderTower.h/.cpp`
- **Box:** 400×530, **tower slot** (new in the shared base: TakeIn takes out only another tower). Canvas 96, 256:
  under every bug (the basketball score bug ends at y 240) and above the lower third (y 800).
- **Two modes, from what the data has:**
  - **ORDER** (a running order; for this race only the official finish). Interval: **LEADER** for P1; a gap
    **exactly as sent** (`+0.010`, never reformatted, and never 0: a gap of 0 would read as a tie and is refused);
    **+1 LAP / +N LAPS** for laps down; **blank** when the data has no gap (here P3-P31: the source has no gaps
    behind second).
  - **LED** (laps led so far; the source has only the leader of each lap, not the running order). Drivers who
    have led, most laps first; interval **N LAPS**; the leader of the current lap outlined.
- **Paging:** ten rows a page; `Page` picks which, and the footer reads `1-10 OF 40`.
- **Car numbers** are plain text on a neutral plate: no team colours, no logos.
- **Credit:** the data's credit line (required). **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED,
  updates held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateLeaderTower` | `Mode` (`ORDER`/`LED`), `Title`, `Lap`, `Laps`, `Rows` (array of `pos\|car\|driver\|gap\|laps_down\|laps_led`), `Page` (0-based), `LeadChanges`, `Highlight` (car number or empty), `Tag`, `Credit` | One atomic update. **Refused** (logged, nothing changes) if: mode isn't ORDER or LED; title or credit is empty; not `0 <= Lap <= Laps <= 999`; LeadChanges < 0; more than 60 rows; positions not 1..N in order; a car number isn't 1-3 digits or repeats; a driver is empty; page out of range. ORDER: a gap isn't digits.digits above 0; a car has a gap and laps down; P1 has either; gaps or laps down decrease down the order. LED: a row has a gap or laps down, laps led < 1 or increasing down the order, or adding up past `Lap`. Driver names trim at a word boundary (20), with a warning. A Highlight not in the rows: nothing outlined, with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated (wipes in from the left). Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownMode`, `ShownTitle`, `ShownKicker`, `ShownRows` (`pos|car|DRIVER|interval`
for the page shown), `ShownPage`, `ShownLeadChanges`, `ShownHighlight`, `ShownTag`, `ShownCredit`; `ModeValue`,
`LapValue`, `RowsValue`; `bOnAir`, `bDataDelayed`, `Slot`, `CanvasRect`, `bInTitleSafe`, `LastTakeIn`.

Any lap of the race, or the finish, from the processed results (`data/classics/daytona500_2016.json`):

```bash
scripts/rc_leadertower.sh state --lap 57
```

```bash
scripts/rc_leadertower.sh state --final --page 3
```

Laps led at lap N come from the lap-leader table (laps led by lap N); a tie goes to whoever led first. Lead
changes at lap N: leader runs started by lap N, less one.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Leader Tower**, drag it into the viewport.
2. **Details → Transform**: **Location** `X 200, Y 100, Z -374`, **Rotation** `X 0, Y 0, Z -90` (check the Z
   rotation: at 0 the tower is edge-on to the camera, 0 px wide, and the test fails on its canvas rect).
3. **File → Save Current Level**.

**2. Allowlist** (already in `Config/DefaultRemoteControl.ini`; check after restarting the editor):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCLeaderTower` | `UpdateLeaderTower` |
| `/Script/CommonCourtBroadcast.CCLeaderTower` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCLeaderTower` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCLeaderTower` | `TakeOut` |

## Test

```bash
scripts/test_leadertower.sh
```

Ten states, 3 s apart (`DELAY=5` to slow down), from the race except the marked test text. It reads values back,
checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCLeaderTower`) |
|---|---|---|
| 1 | Tower wipes in from the left: **DAYTONA 500**, REPLAY plate, **LAP 57/200 · LAPS LED**: Hamlin 34 LAPS (outlined), Earnhardt Jr. 15, Kyle Busch 4, Elliott 3, Newman 1 LAP; LEAD CHANGES 5, 1-5 OF 5 | TakeOut / TakeIn |
| 2 | **LAP 199/200**: Kenseth outlined (40 laps), LEAD CHANGES 19, 1-10 OF 15 | none |
| 3 | **FINAL · RUNNING ORDER**: 1 Hamlin **LEADER** (outlined), 2 Truex **+0.010**, 3-10 with blank intervals; LEAD CHANGES 20, 1-10 OF 40 | none |
| 4 | Rows 31-40: Mears and Bowyer **+1 LAP**, Biffle +2 LAPS … Buescher and DiBenedetto **+109 LAPS**; **ROBERT RICHARDSON** (trimmed) | `Driver "Robert Richardson Jr." is 21 characters; trimmed…` |
| 5 | Amber top edge, kicker **DATA DELAYED**; still rows 31-40 | `UpdateLeaderTower received while data is delayed…` |
| 6 | Rows 11-20 | none |
| 7 | Nothing changes | refusals: `gap "0.000"…`, `has a gap and laps down`, `gap "abc"…`, `…with position 3`, `car number "11"…`, `page 4 is not 0-3`, `lap 201 of 200…`, `Mode "TOP"…`, `Credit is empty…` |
| 8 | P1 reads **BARTHOLOMEW** (test text) | `Driver "Bartholomew Montgomery-Smith III" is 32 characters; trimmed…` |
| 9 | **LAP 0/200 · LAPS LED**, **NO ROWS** | none |
| 10 | The finish; wipes out, then in again | TakeOut / TakeIn |

## Data

Wikipedia's "2016 Daytona 500" (revision 1389080120), CC BY-SA 4.0: the finishing order, laps completed, the leader
of every lap, lead changes, cautions and the 0.010 s margin. Not in the source, so never shown: running order by
lap, gaps behind second, why a car stopped. Source, licence, retrieval date and the raw file's SHA-256 are in
`data/classics/daytona500_2016.json`; `scripts/verify_daytona16.py` checks the ground truth.
