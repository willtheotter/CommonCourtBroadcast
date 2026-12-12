# Classic: 2024 World Series Game 1, Dodgers 6, Yankees 3, 10 innings (replay)

Friday 25 October 2024, Dodger Stadium. The Yankees went ahead 3-2 in the top of the 10th; with two outs and the
bases loaded in the bottom of the 10th, Freddie Freeman hit Nestor Cortes's first pitch for a walk-off grand slam.

`scripts/replay_ws_g1.py` replays it pitch by pitch into four graphics over Remote Control (127.0.0.1 only):

| Graphic | Doc | What it shows |
|---|---|---|
| CC Baseball Bug | [BASEBALLBUG.md](BASEBALLBUG.md) | score, inning, count, outs, bases after every pitch; REPLAY tag |
| CC Pitch Sequence | [PITCHSEQUENCE.md](PITCHSEQUENCE.md) | the at-bat so far, pitch by pitch, then its result (card slot) |
| CC Spray Chart | [SPRAYCHART.md](SPRAYCHART.md) | every ball in play so far, both teams, the newest outlined (card slot) |
| CC Lower Third | [LOWERTHIRD.md](LOWERTHIRD.md) | each run-scoring play, tagged REPLAY |

## Run

Unreal open with level Main and the four graphics placed (each doc's Setup). First, with nothing sent:

```bash
scripts/replay_ws_g1.py --dry-run
```

It builds every update, checks them, and runs the end check on what it built: it must print `PASS`. Then:

```bash
scripts/replay_ws_g1.py --jump
```

From the bottom of the 10th (about 30 s at 20x): Smith, Lux, Edman, Ohtani, the intentional walk to Betts, then
Freeman's first pitch: the pitch card shows `X  IN PLAY` and `HOME RUN · 4 RUNS SCORE`, the bug goes to FINAL/10
LAD 6 NYY 3, the lower third reads **Freddie Freeman / WALK-OFF GRAND SLAM · LAD 6, NYY 3**, and two seconds later
the spray chart comes in with all 59 balls in play and the slam outlined past the right-field fence (zone 9D).
`--hold 7` keeps the pitch card on the slam (FINAL/10 on the bug, the lower third up) for 7 s instead of two
before the spray chart (the demo uses `--speed 5 --hold 7`, about 1¾ minutes).

```bash
scripts/replay_ws_g1.py
```

The whole game (about 9 minutes at 20x). `--speed 1|5|20`; Ctrl-C stops (the graphics keep what they show).

## How it plays

- **Pace is nominal.** Retrosheet has no times. The replay puts a pitch every 15 s, 30 s between at-bats and
  2 minutes between half innings (about 2 h 40 min at 1x), and never shows a clock or a time on air.
- **Each at-bat:** the pitch card comes in empty ("NO PITCHES YET") with the situation as the at-bat began; each
  pitch adds a row and moves the bug's count; the last pitch adds the result, and the bug moves to the play's
  outs, runners and score (the next half inning after a third out, FINAL/10 after the last play).
- **Steals and the like** during an at-bat (SB2, SB3 in this game) show on the bug after the pitch they followed,
  as the data orders them.
- **Ball in play:** the result is held 2 real seconds (at any speed), then the spray chart takes the card slot
  with every ball in play so far and this one outlined. The pitch card comes back at the next at-bat.
- **Run-scoring plays** get a lower third, built only from the play's own fields: batter; what it was (the same
  words as the pitch card's result); GRAND SLAM for a four-run home run, WALK-OFF when the home team takes the lead
  on the game's last play; runs; the score, batting team first. On air 6 s. In this game:

  | Inning | Headline | Subtitle |
  |---|---|---|
  | BOT 5 | Will Smith | SAC FLY TO RF · 1 RUN · LAD 1, NYY 0 |
  | TOP 6 | Giancarlo Stanton | HOME RUN · 2 RUNS · NYY 2, LAD 1 |
  | BOT 8 | Mookie Betts | SAC FLY TO CF · 1 RUN · LAD 2, NYY 2 |
  | TOP 10 | Anthony Volpe | FORCEOUT TO SS · 1 RUN · NYY 3, LAD 2 |
  | BOT 10 | Freddie Freeman | WALK-OFF GRAND SLAM · LAD 6, NYY 3 |

## The end check

After the last play it reads the graphics back and compares them with the ground truth
(`scripts/verify_ws_g1.py`):

- bug: LAD 6, NYY 3, FINAL/10; runs by inning (full replay), read at each half-inning change:
  NYY `0 0 0 0 0 2 0 0 0 1`, LAD `0 0 0 0 1 0 0 1 0 4`;
- pitch card: Freeman vs Nestor Cortes, BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2, one pitch `1|X|IN PLAY|0-0`,
  HOME RUN · 4 RUNS SCORE, Retrosheet's notice;
- spray chart: the slam outlined (`Freddie Freeman|HR|9D`), 59 balls (10 1B, 3 2B, 2 3B, 2 HR, 42 not hits),
  none without a location;
- lower thirds: five in a full replay, their plays' runs adding up to 9; the slam's reads WALK-OFF GRAND SLAM,
  the bug on it reads FINAL/10 LAD 6 NYY 3, and LAD trailed just before it.

`PASS` (exit 0) or `FAIL: n check(s)` (exit 1).

## Data

Retrosheet's event file, processed by `scripts/build_ws_g1.py` into `data/classics/ws_2024_g1.json` (source URL,
SHA-256, retrieval date and what was changed are in its `source`). Retrosheet records results, not measurements:
no pitch location, speed or type and no hit coordinates, so none are shown; spray chart spots are zone centres.
Its notice is on the pitch card and the spray chart, in full:

> The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested parties
> may contact Retrosheet at "www.retrosheet.org".

Team codes are mapped for display only (`data/onair_codes.json`: NYA → NYY, LAN → LAD). No logos.
