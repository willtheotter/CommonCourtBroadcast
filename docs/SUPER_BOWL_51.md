# Classic: Super Bowl LI, Patriots 34, Falcons 28 (OT) (replay)

Sunday, Feb 5, 2017, NRG Stadium, Houston. Tom Brady and the Patriots came back from 28–3 down late in the
3rd quarter, scoring the final 31 points, in the first Super Bowl decided in overtime.
`scripts/replay_sb51.py` plays the game from the processed timeline into five graphics over Remote Control,
then reads them back and checks the ground truth.

| Graphic | Slot | What it gets |
|---|---|---|
| Football bug ([FOOTBALLBUG.md](FOOTBALLBUG.md)) | bug | every snap: score, quarter and clock (OT shown as OT), down & distance, possession, REPLAY; FINAL/OT at the end |
| Pass chart ([PASSCHART.md](PASSCHART.md)) | card | Brady's attempts by zone (air yards × left/middle/right), on air while NE has the ball |
| QB duel ([QBDUEL.md](QBDUEL.md)), the QB line card | card | Brady (NE) and Ryan (ATL) passing lines, on air while ATL has the ball |
| Stat card ([STATCARD.md](STATCARD.md)) | card | at the end: James White's line, receiving and rushing |
| Lower third ([LOWERTHIRD.md](LOWERTHIRD.md)) | lower third | the opener, every touchdown, both two-point conversions, DOWN 28–3, and three at the end |

## Run

Dry run first: every update is built and checked, and the ground truth is checked on what would be shown.
Nothing is sent.

```bash
scripts/replay_sb51.py --dry-run
```

The whole game at 20x (about 4 minutes plus the lower thirds):

```bash
scripts/replay_sb51.py
```

From two minutes of game time before the tying two-point catch, through overtime (about 2 minutes at 5x):

```bash
scripts/replay_sb51.py --jump --speed 5 --hold 7
```

`--speed` is 1, 5 or 20 game seconds per real second. `--hold 7` adds 7 real seconds to the lower thirds for
DOWN 28–3, the tying catch and the OT touchdown (each is up 6 s anyway). Ctrl+C stops it; the graphics keep
what they show.

## How it plays

- **Snap to snap**, as in the Rams–Chiefs replay ([RAMS_CHIEFS.md](RAMS_CHIEFS.md)): the bug moves to each
  snap with the score after the play before, and that play's result reaches the duel and the pass chart.
- **One card at a time**: Brady's pass chart while New England has the ball, the QB line card otherwise.
- **Lower thirds** wait for each other: each is up at least 6 s and the replay pauses while they queue.
  - The opener: *SUPER BOWL LI · FEB. 5, 2017* / *NRG STADIUM, HOUSTON · DATA: NFLVERSE, CC BY 4.0*.
  - Each touchdown, after its try: *James White* / *5-yd TD pass from Tom Brady · NE 9, ATL 28*.
  - Successful two-point conversions: *Danny Amendola* / *2-pt catch from Tom Brady · ties it 28–28 · 0:57 left*.
  - After the extra point that made it 28–3: *DOWN 28–3* / *ATL 28, NE 3 · 8:31 LEFT IN THE 3RD*.
  - At the end: *31 STRAIGHT POINTS* / *NE 31, ATL 0 FROM DOWN 28–3*, *JAMES WHITE · 3 TD*, and
    *FIRST SUPER BOWL DECIDED IN OT* with the Wikipedia credit.
- **White's line** on the stat card: REC / CAR 14 | 6, YARDS 110 | 29, TD 1 | 2 (two-point tries left out).
- **Team codes**: NE and ATL, as the data has them.

## The end check

| Check | Read from |
|---|---|
| Final NE 34, ATL 28, FINAL/OT | bug |
| Brady 43/62, 466, 2 TD, 1 INT; Ryan 17/23, 284, 2 TD, 0 INT | QB line card |
| Brady 43/62, 466, 2 TD, 1 INT | pass chart |
| White 14 catches, 110 yards, 3 TD (receiving + rushing) | stat card |
| White's OT touchdown, a 2-yard run | lower third, as shown |
| Amendola's two-point catch: bug at 4TH 0:57, 28–28 | bug, when its lower third was up |
| DOWN 28–3: bug at 3RD 8:31, NE 3, ATL 28 (full runs) | bug, when its lower third was up |
| NE scored the final 31, ATL none (full runs) | bug, from DOWN 28–3 to FINAL |
| First Super Bowl decided in OT, Wikipedia credit | lower third |

It prints each check and `PASS` or `FAIL: n check(s)` (exit 0 / 1).

## Data

`data/classics/super_bowl_51.json`, built by `scripts/build_sb51.py` from nflverse's 2016 play-by-play and
roster (game `2016_21_NE_ATL`), and checked by `scripts/verify_sb51.py` against every ground-truth number.
Official-stat rules: a spike is an incomplete pass attempt (Ryan's 23rd), sacks and two-point tries aren't
attempts, and plays wiped out by penalties don't count. Licence CC BY 4.0. Credit, on the pass chart, the duel
and lower thirds: *Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0.* NFL data belong to
their respective owners and are governed by their terms of use; this is a personal, non-commercial demo.

The facts not in play-by-play are quoted in the timeline's `facts` block from Wikipedia's "Super Bowl LI" at
revision 1391201419 (CC BY-SA 4.0): first Super Bowl decided in overtime; 28–3 with 8:31 left in the 3rd;
Ryan 17 of 23 for 284 yards (the last two also match the data).
