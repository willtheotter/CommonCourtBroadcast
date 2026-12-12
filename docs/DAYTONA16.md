# Classic: 2016 Daytona 500, Hamlin over Truex by 0.010 s (replay)

The closest finish in the race's history: Denny Hamlin beat Martin Truex Jr. to the line by 0.010 seconds, after
leading 95 of the 200 laps. `scripts/replay_daytona16.py` replays it lap by lap into three graphics over Remote
Control (127.0.0.1 only):

- the **leader tower** (`ACCLeaderTower`, [LEADERTOWER.md](LEADERTOWER.md)), on air the whole race;
- the **lower third** (`ACCLowerThird`) for each lead change;
- the **photo finish card** (`ACCPhotoFinish`, [PHOTOFINISH.md](PHOTOFINISH.md)) at the flag.

Every graphic carries the **REPLAY** tag; the tower and the card carry the data's credit line.

## Run

Check every update first, without Unreal (it runs the end check on what it built):

```bash
scripts/replay_daytona16.py --dry-run
```

The last lap and the finish (about 20 seconds, plus 16 s of tower pages):

```bash
scripts/replay_daytona16.py --jump
```

The whole race at 20x (about 10 minutes); `--speed 5` or `--speed 1` to slow down, Ctrl-C to stop (the graphics
keep what they show):

```bash
scripts/replay_daytona16.py
```

Unreal must be open with level Main loaded and the three graphics placed (each doc gives the placement).

## How it plays

| When | Tower | Lower third | Photo finish |
|---|---|---|---|
| Each lap | **LAP n/200 · LAPS LED**: drivers who have led, most laps first; the lap's leader outlined; LEAD CHANGES | | |
| A lead change (20 of them) | the new leader outlined | **Driver** / TAKES THE LEAD · LAP n · LEAD CHANGE k, 5 s or until the next | |
| The flag (after lap 200) | **FINAL · RUNNING ORDER**: LEADER, +0.010, blank, +N LAPS | Hamlin's (lap 200) goes out after 5 s | |
| 2 s later | pages 2, 3, 4, then 1, 4 s each | | slides in: **0.010 SECONDS**, the top 4, laps led |

- **Pace is nominal.** The data has no lap times, only the time of race (3 hours, 10 minutes, 25 seconds), so every
  lap takes 11425 / 200 = 57.1 s of race time. Real laps varied (cautions especially); no time is shown on air.
- **Laps led, not the running order,** during the race: the source has the leader of each lap, not where everyone
  else ran.
- **No cautions.** The source has their count (6, for 31 laps) but not when they ran.
- Laps 156-159 change leader every lap, so those lower thirds replace each other at 20x.

## The end check

Read back from the graphics after the finish; prints `PASS` (exit 0) or `FAIL: n check(s)` (exit 1).

| Check | Expected |
|---|---|
| Tower on lap 200 | `LAP 200/200 · LAPS LED`, car 11 outlined, `1|11|DENNY HAMLIN|95 LAPS` |
| Tower at the finish | `FINAL · RUNNING ORDER`; Hamlin LEADER, Truex +0.010, Kyle Busch and Harvick (blank); 20 lead changes |
| Photo finish | `0.010 SECONDS`; Hamlin, Truex, Kyle Busch, Harvick; `HAMLIN LED 95 OF 200 LAPS · 20 LEAD CHANGES` |
| Lower thirds | all 20 lead changes (full replay only); the last is Denny Hamlin, `TAKES THE LEAD · LAP 200 · LEAD CHANGE 20` |
| Not checked | Kyle Busch +0.102 and Kevin Harvick +0.147: not in the source, never shown |

Before playing, the replay runs `scripts/verify_daytona16.py`'s checks on the data and refuses to play if any fails.

## Data

`data/classics/daytona500_2016.json`, built by `scripts/build_daytona16.py` from Wikipedia's "2016 Daytona 500"
(revision 1389080120, CC BY-SA 4.0); source, retrieval date and the raw file's SHA-256 are in the file. Credit on
air: `Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0`.
