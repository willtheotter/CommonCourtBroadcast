# Classic: 2025 NLCS Game 4, Dodgers 5, Brewers 1 (replay)

Friday, Oct 17, 2025, Dodger Stadium. The Dodgers finished a four-game sweep of the Brewers. Shohei Ohtani hit
three solo home runs (1st, 4th, 7th), went 3-for-3 with a walk, and struck out ten in six scoreless innings.
`scripts/replay_nlcs_g4.py` plays it from the processed timeline into five graphics over Remote Control, then
reads them back and checks the ground truth.

| Graphic | Slot | What it gets |
|---|---|---|
| Baseball bug ([BASEBALLBUG.md](BASEBALLBUG.md)) | bug | after every pitch: count, outs, bases, score; FINAL at the end |
| Pitch sequence ([PITCHSEQUENCE.md](PITCHSEQUENCE.md)) | card | Ohtani's plate appearances, batting or pitching, pitch by pitch (all ten strikeouts in a full run) |
| Spray chart ([SPRAYCHART.md](SPRAYCHART.md)) | card | after each of his balls in play: his balls so far, the latest outlined |
| Stat card ([STATCARD.md](STATCARD.md)) | card | at the end: his two-way line, AT THE PLATE and ON THE MOUND |
| Lower third ([LOWERTHIRD.md](LOWERTHIRD.md)) | lower third | the opener, every run-scoring play, his 10th strikeout, his exit, two at the end |

## Run

```bash
scripts/replay_nlcs_g4.py --dry-run
```

```bash
scripts/replay_nlcs_g4.py
```

```bash
scripts/replay_nlcs_g4.py --jump --speed 5
```

```bash
scripts/replay_nlcs_g4.py --highlights --speed 5 --hold 7
```

- No option: the whole game pitch by pitch at 20x (about 6 minutes plus lower thirds).
- `--jump`: from his 10th strikeout (top 6) to the end.
- `--highlights`: only his three home runs, the 10th strikeout, and his exit (his walk is on the stat card).
  About 2 minutes at 5x; the demo uses this mode.
- `--hold 7`: adds 7 real seconds to the lower thirds for his home runs, the 10th strikeout and his exit.

Add `--dry-run` to any of them to check it without Unreal. Ctrl+C stops it; the graphics keep what they show.

## How it plays

- **Pace.** The data has no times, so the replay uses a nominal pace that is never shown on air: a pitch every
  15 s, 30 s between plate appearances, 2 minutes between half innings, and 10 s between highlights.
- **The card slot.**
  - The pitch card is on air for Ohtani's plate appearances.
  - After one of his balls in play, his spray chart comes in and stays until his next plate appearance.
  - Other plate appearances clear the pitch card.
- **Lower thirds.** Each is up at least 6 s. A new one waits for the one on air, and the replay waits with it.
  - The opener: *2025 NLCS GAME 4 · OCT. 17, 2025* / *MIL AT LAD · DODGER STADIUM · DATA: RETROSHEET*.
  - Each run-scoring play, built from that play's own fields: *Shohei Ohtani* / *SOLO HOME RUN · BOT 1 · LAD 1, MIL 0*.
  - His 10th strikeout: *STRIKEOUT NO. 10 · STRIKEOUT SWINGING · TOP 6*.
  - His exit, counted from the data: *SHOHEI OHTANI · ON THE MOUND* / *6.0 IP, 2 H, 0 R, 3 BB, 10 K*.
  - At the end, credited to Wikipedia: *SWEEP 4–0 · OHTANI NLCS MVP* and *FIRST PITCHER WITH 3 HR, 10 K*.
- **The stat card** shows his two-way line:

  | Row | At the plate | On the mound |
  |---|---|---|
  | H-AB / IP | 3-3 | 6.0 |
  | HR / K | 3 | 10 |
  | RBI / H | 3 | 2 |
  | RUNS | 3 | 0 |
  | BB | 1 | 3 |

- **Innings pitched, settled from the data: 6.0.** He got 18 outs. He also faced two batters in the 7th (a walk
  to Yelich, then a single by Contreras) without getting an out. That is what "six-plus" means in some
  accounts. Both runners were stranded, so he was charged with no runs.

## The end check

| Check | Read from |
|---|---|
| LAD 5, MIL 1, FINAL | bug |
| The two-way line above | stat card |
| 3 balls in play, all home runs; the 7th-inning one (zone 78XD) outlined | spray chart |
| Home-run lower thirds: solo, BOT 1, 4 and 7 (BOT 7 only with `--jump`) | lower third, as shown |
| 10th strikeout: its lower third; the pitch card shows Shohei Ohtani (LAD), STRIKEOUT SWINGING | lower third and pitch card |
| 10 strikeouts by Ohtani shown on the pitch card (full runs) | pitch card |
| His exit line: 6.0 IP, 2 H, 0 R, 3 BB, 10 K | lower third |
| Sweep and NLCS MVP; first pitcher with 3 HR and 10 K, both with the Wikipedia credit | lower third |

## Data

- **Play-by-play.** `data/classics/nlcs_2025_g4.json` is built by `scripts/build_nlcs_g4.py` from Retrosheet's
  2025 post-season event files (`2025NLCS.EVE`, game LAN202510170). It uses the same parser, game-state replay
  and refusals as the 2024 World Series Game 1.
- **Checks.** `scripts/verify_nlcs_g4.py` checks every ground-truth number, from the timeline alone.
- **Retrosheet notice**, on the pitch card and the spray chart:

  > The information used here was obtained free of charge from and is copyrighted by Retrosheet. Interested
  > parties may contact Retrosheet at "www.retrosheet.org".

- **Wikipedia facts.** These aren't in a single game's events, so they are quoted in the timeline's `facts`
  block at fixed revisions (CC BY-SA 4.0):
  - the four-game sweep and Ohtani as NLCS MVP: "2025 National League Championship Series", revision 1388951658;
  - first pitcher with 10 strikeouts and three home runs in a game: "Shohei Ohtani", revision 1388975095.
- **Not in the data:** pitch speed, type and location; hit coordinates, exit speed and distance. None of these
  are shown.
