# Classic: Rams 54, Chiefs 51 (replay)

Monday, Nov 19, 2018, Los Angeles Memorial Coliseum. `scripts/replay_rams_chiefs.py` plays the game from the
processed timeline into four graphics over Remote Control, then reads them back and checks the ground truth.

| Graphic | Slot | What it gets |
|---|---|---|
| Football bug ([FOOTBALLBUG.md](FOOTBALLBUG.md)) | bug | every snap: score, quarter and clock, down & distance, possession, REPLAY |
| QB duel ([QBDUEL.md](QBDUEL.md)) | card | both passing lines after every pass or run; Goff's rushing TD as a note |
| Pass chart ([PASSCHART.md](PASSCHART.md)) | card | the chosen QB's attempts (`--qb mahomes` or `goff`) |
| Lower third ([LOWERTHIRD.md](LOWERTHIRD.md)) | lower third | each touchdown for 6 s, tag REPLAY |

## Run

Dry run first: every update is built and checked against the same rules the graphics apply, and the ground
truth is checked on what would be shown. Nothing is sent.

```bash
scripts/replay_rams_chiefs.py --dry-run
```

Then the game, at 20x (about 3 minutes), with the pass chart for Mahomes:

```bash
scripts/replay_rams_chiefs.py
```

Other ways in:

```bash
scripts/replay_rams_chiefs.py --speed 5 --qb goff
```

```bash
scripts/replay_rams_chiefs.py --jump
```

`--speed` is 1, 5 or 20 game seconds per real second. `--jump` starts about a minute of game time before Goff to
Everett (Q4 2:55, Mahomes to Conley for KC's last lead); everything earlier is set at once and its touchdowns
get no lower third. `--hold 7` pauses the replay 7 real seconds on Goff to Everett, its lower third up (the demo
uses `--speed 5 --hold 7`). Ctrl+C stops it; the graphics keep what they show.

## How it plays

- **Snap to snap.** Each play is sent at its snap time (scaled): the bug moves to that snap with the score after
  the play before, and that play's result reaches the duel and the pass chart. The clock steps from snap to
  snap rather than running: the data has the clock at each snap, not in between.
- **One card at a time.** The pass chart is on air while the chosen QB's team has the ball, the duel
  otherwise. Both are updated all the time (off air they hold the values), so whichever comes in is current.
- **Touchdown lower thirds** come only from the scoring play's fields: the scorer as the headline; the kind,
  yards and passer, and the score after the touchdown (before the extra point) as the subtitle. For example,
  *Gerald Everett* / *40-yd TD pass from Jared Goff · LAR 53, KC 51*. Return touchdowns show no yards: the
  data's yards for those plays are the offense's, not the return's, so they'd be wrong.
- **Team codes** on air go through `data/onair_codes.json` (LA → LAR).

## The end check

After the last play the bug goes to FINAL, and the duel and pass chart get the lines counted from the timeline
(not the ground truth, so the check means something). Then it reads the graphics back:

| Check | Read from |
|---|---|
| Final LAR 54, KC 51, FINAL | bug |
| KC 7-16-7-21, LAR 13-10-17-14 (full runs) | bug, read at the start of each quarter and at the end |
| Mahomes 33/46, 478, 6 TD, 3 INT; Goff 31/49, 413, 4 TD, +1 RUSH TD | duel |
| The chosen QB's line, NO LOCATION 0 | pass chart |
| 14 touchdown lower thirds, Ebukam's fumble and interception returns (full runs) | lower third, as each was shown |
| Goff to Everett, 40 yards: bug at 4TH 1:49, LAR behind before and ahead after | bug and lower third when it was on air |

It prints each check and `PASS` or `FAIL: n check(s)` (exit 0 / 1).

## Data

`data/classics/rams_chiefs_2018.json`, built by `scripts/build_rams_chiefs.py` from nflverse's 2018 play-by-play
and roster, and checked by `scripts/verify_rams_chiefs.py`. Licence CC BY 4.0. Credit, on the duel and the pass
chart: *Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0.* NFL data belong to their respective
owners and are governed by their terms of use; this is a personal, non-commercial demo.
