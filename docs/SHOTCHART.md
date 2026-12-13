# CC Shot Chart (C++), Kobe's 81

A shot chart built entirely in code (`ACCShotChart`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
after the web app's `shot-chart` template, with the half court drawn to scale in 3D. It replays
**Kobe Bryant's 81** (Lakers 122, Raptors 104, Jan 22, 2006, Staples Center) over Remote Control on
`127.0.0.1:30010`.

```
                                       ┌──────────────┐
                                       │ ● REPLAY     │   always on: this graphic only shows a replay
 ┌─────────────────────────────────────┴──────────────┤   3 px accent edge (amber while delayed)
 │ KOBE BRYANT                          SHOT CHART     │   player 30, kicker 18 (DATA DELAYED when held)
 │   ┌──────────── baseline (leans away) ───────────┐  │
 │   │      ○✕   ┌── lane ──┐        8/9 ●          │  │   court 560 px wide = 50 ft (11.2 px/ft),
 │   │  ◎        │    ●     │   ✕                   │  │   tilted back 22°, lines 2 px slabs
 │   └──────────── half-court line (pivot) ─────────┘  │
 │ ● Made   ✕ Missed   ◯ 3-pt attempt                  │
 │ FG        3PT       │ FT                            │
 │ 28-46     7-13      │ 18-20  no court location      │   values 52
 └─────────────────────────────────────────────────────┘   600 × 740
```

- **Source:** `Source/CommonCourtBroadcast/CCShotChart.h/.cpp`
- **Court:** NBA dimensions, the same geometry as common-court's `classics/court.ts`: baseline 5.25 ft
  behind the hoop, 16 ft lane, free-throw line at 19 ft with a 6 ft circle, backboard, rim, 4 ft
  restricted arc, 22 ft corners meeting the 23.75 ft arc, and half of the centre circle. Lines are thin
  slabs (instanced cubes; arcs are chains of short slabs) on a Panel Deep floor. The court pivots on its
  half-court line and leans back by `CourtTilt` (22°), so the baseline end recedes. The court is set
  forward by its lean, so its far edge rests on the card and the half-court edge stands out from it.
  **Aimed at the camera** (`bAimCourtAtCamera`, on): seen from ProgramCamera, that standing-out edge was magnified
  and, the card being right of centre, pushed outward past the card and title safe (to x 1873). The court is scaled
  and shifted about that edge so that, from the program frame (the camera rig's, so camera moves don't drag it), the
  edge lands exactly where the flat court's would: still 22° tilted and in perspective, inside the card (x 1825).
- **Markers stand off the floor** (4 px): made = amber **filled disc**, missed = grey **X** (shape, not
  only colour), 3-point attempts get a **ring** (amber if made, grey if missed). Shots are plotted exactly
  where the source puts them, in whole feet. Several attempts on one spot get **made/attempted** beside
  them (the source puts all 9 layups and dunks on the rim: **8/9**).
- **New shot:** pops in (0 → 1.3 → 1 over 0.35 s) with an amber ring that expands and thins over 1.1 s.
  Taking the chart to air doesn't pop anything.
- **Take in / out:** staged over 0.8 s: the card grows down, the text unfolds, the court swings up from
  edge-on to its tilt, then the markers grow in. Take out runs it backwards.
- **REPLAY tag:** 180×52 above the card's top-right corner: Panel plate, 2 px amber frame, amber dot,
  REPLAY 26. It is part of the actor and there is no switch to hide it.
- **FT:** free throws have no court location, so they're a counter of their own, as on the web.

## Data: where it comes from

The timeline is the common-court web app's processed `kobe81.json`, **read in place, never copied** into
this repo (the decision was option (a)). It's from ESPN's play-by-play, under Disney's terms of use
(personal, non-commercial). Default path:
`~/WebStorm/common-court/src/features/broadcast/classics/kobe81.json`; set `KOBE81_JSON` to use another.
The scripts refuse to run if it no longer adds up to the box score (FG 28-46, 3PT 7-13, FT 18-20).

Licence check (2026-12-12):
- **No open licence.** The common-court repo has no LICENSE file, and the timeline has no `licence` field
  (the F1 classic has one: CC BY-NC-SA 4.0). Its `source` says: ESPN game summary (play-by-play), event
  260122013, retrieved 2026-12-11 "for a non-commercial portfolio demo; only this processed timeline is kept."
- **What this repo holds:** no events, no shot locations. Only the read path, the field names, and the box-score
  totals the scripts check against (28-46, 7-13, 18-20, 81 pts). Those are facts, also in the official box score.
- **What that allows:** replaying and recording it for a personal, non-commercial portfolio demo, as the source
  record says. Not redistributing `kobe81.json`, and not using the chart or a recording of it commercially.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateShotChart` | `Player` (string), `Shots` (array of `"x\|y\|made\|value\|seq"`), `Latest` (int, seq of the newest shot, 0 for none), `FG`, `ThreePT`, `FT` (`"made-attempted"`) | One atomic update. **Refused** (logged, nothing changes) if `Player` is empty, a counter isn't `made-attempted` with made ≤ attempted, or `FG` / `ThreePT` don't match the shots plotted. A shot that isn't five numbers, has made ≠ 0/1, value ≠ 2/3, a seq that isn't a positive whole number or repeats, or lies off the half court (x 0–50, y −5.25–41.75 ft) is **dropped with a warning**, never moved. After drops, the counters must still match. More than 100 shots: the rest are dropped. `Player` over 24 characters is trimmed with a warning (shown in capitals). A `Latest` not among the shots warns and nothing pops. |
| `SetDataDelayed` | `bDelayed` | `true`: holds the chart; the kicker reads DATA DELAYED and the top edge turns amber; updates are stored. `false`: the latest update appears (its newest shot pops). |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownPlayer`, `ShownShotCount`, `ShownFG`, `ShownThreePT`, `ShownFT`,
`ShownStacks` (`"x,y:made/attempted"`), `LastPopSeq`, the latest received `ShotsValue`, `FGValue`, etc.,
`bOnAir`, `bDataDelayed`.

## Replay

```bash
scripts/replay_shotchart.py --speed 20
```

- `--speed 1`, `5` or `20` (game seconds per real second; the 48-minute game takes 48, 9.6 or 2.4 minutes).
- `--dry-run` sends nothing: it puts every event (46 field goals, 20 free throws) through the payload
  builder and the printout, applies the chart's shot rules, checks the running points against the timeline,
  and exits 1 on any problem. `test_shotchart.sh` runs it first.
- `--from 3` starts at the 3rd quarter: everything before appears at once, then it plays.
- It clears DATA DELAYED, sends the starting state, takes the chart on air, then sends the full state after
  each Kobe field goal or free throw at its game time, printing `Q3 6:21  makes 3   39 pts   FG …`.
- At the end it checks the totals against the box score and exits 0, or 1 if they differ. The last line reads
  `Final: FG 28-46, 3PT 7-13, FT 18-20, 81 pts  (matches the box score …)`. Ctrl-C stops it;
  the chart keeps what it shows.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Shot Chart**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1028, Y 100, Z -373`, **Rotation** `X 0, Y 0, Z -90`.
   That's the web canvas position (box at 1224, 150), relative to the score bug. It shares the stat card's
   spot, as on the web, where only one card is up at a time: the test takes the stat card off air first.
3. **File → Save Current Level**. It's usually named `CCShotChart_0` (the scripts find it, or set `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCShotChart` | `UpdateShotChart` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `TakeOut` |

## Test

```bash
scripts/test_shotchart.sh
```

First a dry run of the whole replay (no Unreal; a failure stops the test before anything goes on air), then
eleven states built from the real timeline (only the long player name is test text), 3 s apart
(`DELAY=5` to slow down). It reads values back after each, checks the editor log, and prints `PASS` or
`FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCShotChart`) |
|---|---|---|
| 0 | The stat card clears (if placed) | `LogCCGraphics: …CCStatCard…: TakeOut` |
| 1 | The shot chart clears; ~1 s later: the card grows down with **REPLAY** above it, **KOBE BRYANT · SHOT CHART**, the court swings up from edge-on and leans back, then 5 markers grow in (3 discs, 2 X's; layup on the rim) | TakeOut / off air / TakeIn / on air |
| 2 | A 6th marker pops in (overshoots, settles) with an amber ring expanding around it | none |
| 3 | Halftime: 18 markers, one ringed 3 (made); **FG 10-18, 3PT 1-2, FT 5-6** | none |
| 4 | Name reads **THIS NAME IS LONGER THAN** | Warning: `Player "THIS NAME IS LONGER THAN TWENTY FOUR" is 36 characters; trimmed to "THIS NAME IS LONGER THAN" (MaxPlayerLength = 24).` |
| 5 | Back to **KOBE BRYANT**; markers unchanged (no marker off the court) | Warnings: `Shot 19 "99\|10\|1\|2\|9999" is off the half court…; dropped…` and `Shot 20 "abc" is not x\|y\|made\|value\|seq; dropped…` |
| 6 | Nothing changes | Warning: `UpdateShotChart refused: FG 12-18 doesn't match the 18 shot(s) plotted (10 made); keeping the current values.` |
| 7 | Nothing changes | Warning: `UpdateShotChart refused: Player is empty; keeping the current values.` |
| 8 | Kicker reads **DATA DELAYED** in amber, top edge amber; markers and **FG 10-18** stay | `UpdateShotChart received while data is delayed…` (and `SetDataDelayed(true)`) |
| 9 | Kicker back to SHOT CHART; 33 markers, **FG 21-33, 3PT 5-7, FT 6-7**; the newest pops | `SetDataDelayed(false)` |
| 10 | Final: 46 markers, **FG 28-46, 3PT 7-13, FT 18-20**; **8/9** beside the rim, 2-attempt stacks labelled too; the last shot pops | none |
| 11 | Staged CLEAR (markers shrink, court folds flat, text, card), then staged TAKE | TakeOut … off air, TakeIn … on air |

Then, for the replay: `scripts/replay_shotchart.py --speed 20` and watch the 46 attempts arrive over
about 2.5 minutes, ending on the box-score line.

## Known limits

- **Overlaps the stat card** when both are on air (same spot as on the web). Take one off first.
- **Stacked shots share one spot** (the source's resolution is whole feet; layups and dunks are all on the
  rim). They are labelled, not spread out.
- **At most 8 stack labels**; more log a warning.
- **No fade**: parts grow, unfold and swing in instead (opaque materials; see [GRAPHICS.md](GRAPHICS.md#why-a-wipe-not-a-fade)).
- **Text on the court** tilts with it, so the stack labels lean back too.
