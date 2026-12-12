# CC QB Duel (C++)

Two quarterbacks' passing lines side by side, built entirely in code (`ACCQBDuel`, on `ACCGraphicBase`: see
[GRAPHICS.md](GRAPHICS.md)). Card slot, 640×500 plus a REPLAY tag above it (the stat card's spot). Driven over
Remote Control on `127.0.0.1:30010`. First used for the Classic **Rams 54, Chiefs 51** (2018).

```
                                              ┌──────────┐
                                              │  REPLAY  │   always drawn: this only shows a replayed game
┌─────────────────────────────────────────────┴──────────┤
│ QB DUEL                                                │   DATA DELAYED replaces the kicker
│ PATRICK MAHOMES                            JARED GOFF  │
│ KC                                                LAR  │
│        33/46        │  CMP/ATT  │        31/49         │
│         478         │    YDS    │         413          │   a value the last update changed is
│          6          │    TD     │          4           │   underlined in accent for 3 s
│          3          │    INT    │          0           │
│                                       +1 RUSH TD       │   note per side
│ Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0                       credit (required)
└────────────────────────────────────────────────────────┘
```

- **Source:** `Source/CommonCourtBroadcast/CCQBDuel.h/.cpp`
- **Away on the left, home on the right**, as the bug. Names 28 (narrowed to fit their half), team codes 16
  dim, values 40, labels 16 in a centre column.
- **Change underlines:** each value is compared with what was on screen; the ones that changed get an accent
  underline for `HighlightSeconds` (3 s). A new pair of passers isn't a change, so nothing is underlined then.
- **Note:** free text under each side's line. The replay uses it for a quarterback's own rushing TDs
  (`+1 RUSH TD` for Goff), built from the plays, since a passing line leaves them out.
- **Credit line** at the bottom, required (CC BY 4.0 attribution), as on the pass chart.
- **Take in / out:** wipe and slide up, 0.4 s. **DATA DELAYED:** amber top edge, kicker reads DATA DELAYED,
  updates held (and compared with what was shown when data is back).

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateQBDuel` | per side (`Away…`, `Home…`): `Passer`, `Team`, `CmpAtt` (`"33-46"`), `Yards`, `TD`, `INT`, `Note`; then `Credit` | One atomic update. **Refused** (logged, nothing changes) if a passer or the credit is empty, a `CmpAtt` isn't completions-attempts with completions ≤ attempts, or a TD / INT is negative. Passer over 22 characters, note over 24 and credit over 80 are trimmed with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: amber edge, DATA DELAYED, updates stored. `false`: the latest update appears, changes underlined. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Takes any other card out (card slot). |

Read-only properties for checks: `ShownAwayPasser`, `ShownHomePasser`, `ShownAwayLine` / `ShownHomeLine`
(`"33/46|478|6|3"`), `ShownAwayNote`, `ShownHomeNote`, `ShownTeams` (`"KC|LAR"`), `ShownCredit`, `ShownChanged`
(e.g. `["home CMP/ATT", "home YDS"]`), `UnderlinesVisible`, the latest received `AwayValue` / `HomeValue`.

From the processed timeline (`data/classics/rams_chiefs_2018.json`):

```bash
scripts/rc_qbduel.sh state --upto 3:11:01
```

```bash
scripts/rc_qbduel.sh state --final
```

`--upto Q:MM:SS` counts both lines up to and including that play (as the pass chart counts attempts);
`--final` sends the **ground truth** (from `scripts/verify_rams_chiefs.py`), Goff's rushing TD included.

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC QB Duel**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -1008, Y 100, Z -323`, **Rotation** `X 0, Y 0, Z -90`: the stat
   card's spot (canvas 1184, 156 with the tag). They share the card slot, so only one is ever on air.
3. **File → Save Current Level**. It's usually named `CCQBDuel_0` or `_1` (the scripts find it, or set
   `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCQBDuel` | `UpdateQBDuel` |
| `/Script/CommonCourtBroadcast.CCQBDuel` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCQBDuel` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCQBDuel` | `TakeOut` |

## Test

```bash
scripts/test_qbduel.sh
```

| Step | Viewport | Output Log (`LogCCQBDuel`) |
|---|---|---|
| 1 | Card slides up: **PATRICK MAHOMES** KC, **JARED GOFF** LAR, all 0/0, credit, REPLAY tag | TakeOut / TakeIn |
| 2 | Goff **4/4, 50, 1**, those three underlined | none |
| 3 | Underlines gone | none |
| 4 | Mahomes 18/21, 251, 3; Goff 18/28, 211, 2 and **+1 RUSH TD**; six underlines | none |
| 5 | Amber edge, **DATA DELAYED**; still the Q3 lines | `UpdateQBDuel received while data is delayed…` |
| 6 | **33/46, 478, 6, 3** and **31/49, 413, 4, 0**; changed values underlined (Mahomes' INT too) | none |
| 7 | Nothing underlined | none |
| 8 | Sides swapped: Goff left, Mahomes right; nothing underlined | none |
| 9 | Nothing changes | Five refusals: `…CmpAtt "47-46"…`, `…CmpAtt "31/49"…`, `…Credit is empty…`, `…HomePasser is empty…`, `…TD or INT count is negative…` |
| 10 | **PATRICK LAVON MAHOMES** on the left, narrowed to fit; then back to the final | `AwayPasser "Patrick Lavon Mahomes II" is 24 characters; trimmed…` |
| 11 | Slides out, then up again | TakeOut / TakeIn |
