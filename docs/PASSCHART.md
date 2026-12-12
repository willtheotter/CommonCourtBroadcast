# CC Pass Chart (C++)

A quarterback's passes by zone, built entirely in code (`ACCPassChart`, on `ACCGraphicBase`: see
[GRAPHICS.md](GRAPHICS.md)). Card slot, 600×740 plus a REPLAY tag above it (the shot chart's size and spot).
Driven over Remote Control on `127.0.0.1:30010`. First used for the Classic **Rams 54, Chiefs 51** (2018).

```
                                            ┌──────────┐
                                            │  REPLAY  │   always drawn: this only shows a replayed game
┌───────────────────────────────────────────┴──────────┤
│ PATRICK MAHOMES                   KC  PASS CHART     │   DATA DELAYED replaces the kicker
│ AIR YDS     LEFT        MIDDLE       RIGHT           │
│ 20+       │ 1/3     │ │ 1/2     │ │ 3/6     │        │   each zone: cmp/att, yards,
│           │ 25 YDS  │ │ 73 YDS  │ │ 89 YDS  │        │   one marker per attempt (16 at most)
│ 10-19     │ ...                                      │
│ 0-9       │ ...                                      │
│ LOS ─────────────────────────────────────────────    │   line of scrimmage
│ BEHIND    │ 4/4     │ │ -       │ │ 3/4     │        │
│ ■ COMPLETE  □ INCOMPLETE  ★ TD  ✕ INT                │
│ Zones by air yards and direction, not exact spots.   │
│ CMP/ATT 33/46   YDS 478   TD 6   INT 3  NO LOCATION 0│
│ Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0
└──────────────────────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCPassChart.h/.cpp`
- **Zones:** 4 depth bands by **air yards** (behind the line < 0, 0–9, 10–19, 20+) × the data's **pass
  direction** (left, middle, right). Zones, not exact spots: the data has no catch point, and the legend says so.
- **Markers are shapes**, not only colours: filled square = complete, open square = incomplete, star = TD
  (accent), X = interception. The newest attempt's zone is outlined in accent.
- **No location:** an attempt the data gives no air yards or direction for is **counted, never placed**
  (NO LOCATION n). Plotted + no location must equal the official attempts, and completions, yards, TD and INT
  must match the official totals; otherwise the update is **refused** and the chart keeps what it shows.
- **Credit line** at the bottom, required: the data's licence (CC BY 4.0) asks for attribution, and this is
  where the data is on air.
- **Take in / out:** wipe and slide up, 0.4 s. **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED,
  updates held.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdatePassChart` | `Passer`, `Team`, `Attempts` (array of `"air\|direction\|result\|yards\|seq"`), `Latest` (seq, or 0), `CmpAtt` (`"33-46"`), `Yards`, `TD`, `INT`, `Credit` | One atomic update. Attempt: air yards a whole number and direction `left`/`middle`/`right`, **both empty for no location**; result `C` complete, `T` complete for a TD, `I` incomplete, `X` intercepted; passing yards (0 unless complete); seq > 0. An invalid attempt is **dropped with a warning**, which then **refuses** the update (the totals no longer add up). Also refused if `Passer` or `Credit` is empty or `CmpAtt` isn't completions-attempts. Passer over 22 characters and credit over 80 are trimmed with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Takes the stat card or shot chart out (card slot). |

Read-only properties for checks: `ShownPasser`, `ShownTeam`, `ShownZones` (12 × `"band|direction|cmp/att|yards"`,
rows top to bottom), `ShownTotals` (`"33/46|478|6|3"`), `ShownNoLocation`, `ShownLatestZone`, `ShownCredit`,
`MarkersComplete` / `MarkersIncomplete` / `MarkersTD` / `MarkersINT` / `MarkersNotDrawn`, `AttemptsValue`.

From the processed timeline (`data/classics/rams_chiefs_2018.json`):

```bash
scripts/rc_passchart.sh state --qb goff --upto 4:01:56
```

```bash
scripts/rc_passchart.sh state --qb mahomes --final
```

`--upto Q:MM:SS` sends the attempts up to and including that play, with running totals; `--final` sends all of
them with the **ground-truth totals** (from `scripts/verify_rams_chiefs.py`), so the add-up check is made
against numbers from outside the timeline. An attempt is a pass play that isn't a sack or a two-point try.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Pass Chart**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1028, Y 100, Z -373`, **Rotation** `X 0, Y 0, Z -90`: the shot
   chart's spot (canvas 1224, 86 with the tag). They share the card slot, so only one is ever on air.
3. **File → Save Current Level**. It's usually named `CCPassChart_0` or `_1` (the scripts find it, or set
   `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCPassChart` | `UpdatePassChart` |
| `/Script/CommonCourtBroadcast.CCPassChart` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCPassChart` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCPassChart` | `TakeOut` |

## Test

```bash
scripts/test_passchart.sh
```

Ten states, 3 s apart (`DELAY=5` to slow down). After each it checks that the 12 zones plus NO LOCATION add up
to the totals and that the markers drawn match them.

| Step | Viewport | Output Log (`LogCCPassChart`) |
|---|---|---|
| 1 | Card slides up: **PATRICK MAHOMES**, KC; 5/6, 63 yds, a star in **20+ left**, that zone outlined; credit at the bottom; REPLAY tag above | TakeOut / TakeIn |
| 2 | **JARED GOFF**, LAR; 29/46, 409, 4 TD; **20+ right** outlined (the 40-yd TD to Everett) | none |
| 3 | Amber edge, **DATA DELAYED** in the kicker; still 29/46 | `UpdatePassChart received while data is delayed…` |
| 4 | **31/49, 413, 4 TD, 0 INT**; no zone outlined | none |
| 5 | Mahomes: **33/46, 478, 6 TD, 3 INT**; 6 stars, 3 X's; middle-behind shows `-` | none |
| 6 | One marker fewer on the field; **NO LOCATION 1**; totals unchanged | none |
| 7 | Nothing changes | Refusals and drops: `…plotted 45 + no location 0 = 45 att…`, `…direction that isn't left, middle or right…`, `…air yards or a direction but not both…`, `…yards that aren't a whole number…`, `…Credit is empty…`, `…Passer is empty…` |
| 8 | 0-9 left reads **0/20** with two full rows of open squares (16), the rest not drawn | none |
| 9 | Back to Mahomes final | none |
| 10 | Slides out, then up again | TakeOut / TakeIn |
