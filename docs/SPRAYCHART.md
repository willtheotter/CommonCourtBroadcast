# CC Spray Chart (C++)

A spray chart built entirely in code (`ACCSprayChart`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)): every
ball in play on a generic field, by result, for one team, both, or one batter. Card slot. Driven over Remote Control
on `127.0.0.1:30010`. First used for the Classic **2024 World Series Game 1** (Dodgers 6, Yankees 3, 10 innings).

```
                                              ┌──────────┐
                                              │  REPLAY  │   tag above the card (52 + 12 gap)
┌─────────────────────────────────────────────┴──────────┤
│ FREDDIE FREEMAN                    LAD  SPRAY CHART     │   header; DATA DELAYED replaces the kicker
│                  FIELD NOT TO SCALE                     │
│            .-~~~~~~~~~~~~~~~~~~~~~-.                    │   fence arc between the foul lines (±45°)
│          /                  ●HR      \                  │
│         /     □         □             \                │   one marker per ball, at its zone's centre
│                 \     ✦3B     /                         │   infield diamond
│                    \       /                            │
│                       ⌂                                 │
│ ■ 1B  ◆ 2B  ✦ 3B  ● HR  □ OUT                           │   legend: the same shapes
│ Spots are zone centres from the play-by-play, not measured.
│ BIP 5   H 2   1B 0  2B 0  3B 1  HR 1     NO LOCATION 0  │   totals; balls without a spot are counted here
│ The information used here was obtained free of charge … │   Retrosheet's notice, in full, two lines
│ … Retrosheet at "www.retrosheet.org".                    │
└─────────────────────────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCSprayChart.h/.cpp`
- **Box:** 600×740 plus the REPLAY tag above it (canvas 600×804), **card slot**: the pass chart's spot.
- **Field:** generic: foul lines at ±45°, the fence as an arc, the infield diamond. Labelled **FIELD NOT TO SCALE**.
- **Letters never sit on a marker:** each goes in the first of eight places round its marker (right, left, above,
  below, then the diagonals) that touches no marker and no other letter; if none is free, the one covering least.
- **Markers:** hits are **filled shapes with their letter beside them**: square **1B**, diamond **2B**, star **3B**,
  accent disc **HR**. Every other ball in play is an **open square** (`FC` and `E` also get their letter). Balls that
  share a spot are spread round it so each is seen. The newest ball has an accent outline.
- **Filter:** `Batter` shows only that batter's balls (the header becomes his name, the kicker `LAD  SPRAY CHART`);
  empty shows the team (`LAD BATTERS`) or both teams (`ALL BATTERS`).
- **Totals:** `BIP`, hits, 1B, 2B, 3B, HR for the balls shown, and **NO LOCATION** (counted, never placed).
- **Credit:** the data's notice, in full on two lines (required).
- **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED, updates are held until data is back.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateSprayChart` | `Team`, `Batter`, `Balls` (array of `batter\|result\|angle\|depth\|zone\|seq`), `Latest` (int), `BIP`, `Singles`, `Doubles`, `Triples`, `HomeRuns` (int), `Credit` | One atomic update. `result` is `1B`, `2B`, `3B`, `HR`, `OUT`, `FC` or `E`; `angle` −60…60 (degrees from straight-away centre, negative toward the left-field line, ±45 = the lines) and `depth` −0.1…1.2 (0 = home plate, 1 = the fence), both empty for no location; `zone` is the source's code (read-back only); `seq` > 0. **Refused** (logged, nothing changes) if `Credit` is empty, a total is negative, or the balls shown (after the `Batter` filter; plotted + no location) don't add up to the totals. A malformed ball is dropped with a warning, which also refuses the update: the chart never shows numbers that don't add up. `Latest` not among the balls shown: nothing outlined, with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownTitle`, `ShownTeam`, `ShownCounts` (`bip|1b|2b|3b|hr|not hits`),
`ShownNoLocation`, `ShownLatestBall` (`batter|result|zone`), `ShownCredit`, `MarkersSingle`, `MarkersDouble`,
`MarkersTriple`, `MarkersHomeRun`, `MarkersOpen`, `LabelsNotDrawn`; `BallsValue`; `bOnAir`, `bDataDelayed`, `Slot`,
`CanvasRect`, `bInTitleSafe`, `LastTakeIn`.

Any moment of the game, from the processed timeline (`data/classics/ws_2024_g1.json`):

```bash
scripts/rc_spraychart.sh state --team LAD --batter "Freddie Freeman"
```

```bash
scripts/rc_spraychart.sh state --team both --through "Freddie Freeman" --inning 10
```

`--team LAD|NYY|both`, `--batter NAME`, `--through PLAYER [--inning N]` (balls up to and including that plate
appearance, outlined if it was a ball in play). Without `--through`: the whole game.

### Where the spots come from

Retrosheet gives each ball in play a **hit-location zone** (Project Scoresheet's diagram): a fielder's position 1–9
or the gap between two (`78` = left-centre), with `S` shallow, `D` deep, `XD` extra deep, `L` near the line, `M`
toward second base, `F` foul. `scripts/ws_g1.py` (`ZONES`) puts each zone's **centre** on the generic field as an
angle and a depth; a zone that isn't in the table stops the script, never guessed. A home run is drawn just past the
fence. So spots are the zone the scorer recorded, not where the ball landed.

One rule on top: a **hit** (1B, 2B, 3B) recorded in an **infield** zone but **fielded by an outfielder** (7, 8, 9) is
drawn in **that outfielder's zone**, so a ball that reached the outfield isn't drawn in the infield. Freeman's
1st-inning triple is `T7/G5` (a ground ball through the third-base zone, picked up by the left fielder): drawn in
left field, read back as zone `5>7` (recorded > drawn). In this game it moves four hits: `T7/G5`, `D9/G3`, `S8/G6M`,
`S9/G4`. Outs keep their zone (an infield out was fielded in the infield). The legend still says the spots are zones,
not exact spots.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Spray Chart**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1028, Y 100, Z -373`, **Rotation** `X 0, Y 0, Z -90`: canvas 1224, 86
   (with the tag), the pass chart's spot. They share the card slot, so only one card is ever on air.
3. **File → Save Current Level**.

**2. Allowlist** (already in `Config/DefaultRemoteControl.ini`; check after restarting the editor):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCSprayChart` | `UpdateSprayChart` |
| `/Script/CommonCourtBroadcast.CCSprayChart` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCSprayChart` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCSprayChart` | `TakeOut` |

## Test

```bash
scripts/test_spraychart.sh
```

Ten states, 3 s apart (`DELAY=5` to slow down), from the game except the marked test text. It reads values back,
checks the editor log, and prints `PASS` or `FAILED: n check(s)`.

### What you should see

| Step | Viewport | Output Log (`LogCCSprayChart`) |
|---|---|---|
| 1 | Card slides out, then up: **ALL BATTERS**, 28 balls through the top of the 6th; Stanton's **HR** disc past the fence down the left-field line, outlined | TakeOut / TakeIn |
| 2 | **LAD BATTERS**: 32 balls, BIP 32, H 7 | none |
| 3 | **FREDDIE FREEMAN**, kicker **LAD  SPRAY CHART**: 5 balls: a 3B star in left field (fielded there; recorded through the third-base zone), the HR disc past the right-field fence, 3 open squares | none |
| 4 | Amber top edge, kicker **DATA DELAYED**; still Freeman's 5 | `UpdateSprayChart received while data is delayed…` |
| 5 | **ALL BATTERS**, 59 balls, BIP 59, H 17; the slam outlined | none |
| 6 | One open square fewer on the field; **NO LOCATION 1** | none |
| 7 | Nothing changes | `…refused: balls don't add up… plotted 58…`, `…result that isn't 1B…; dropped.`, `…an angle or a depth but not both; dropped.`, `…angle that isn't a number from -60 to 60; dropped.`, `…totals 59 BIP, 11 1B…`, `…Credit is empty…` |
| 8 | **NOBODY HERE** (test text): empty field, BIP 0 | none |
| 9 | **NYY BATTERS**: 27 balls, Stanton's HR | none |
| 10 | Slides out, then up again | TakeOut / TakeIn |

## Data

Retrosheet's event file for the game; source, notice, retrieval date and the raw files' SHA-256 are in
`data/classics/ws_2024_g1.json`, and `scripts/verify_ws_g1.py` checks the ground truth from it. The notice is on the
card, in full: *The information used here was obtained free of charge from and is copyrighted by Retrosheet.
Interested parties may contact Retrosheet at "www.retrosheet.org".*
