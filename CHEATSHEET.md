# Operator cheat sheet

Every command runs from the project folder, with Unreal open on level `Main` and the editor in front. Every
script talks to Remote Control on `127.0.0.1:30010` only, calling allowlisted functions.

## On air in one key

| Do this | Command |
|---|---|
| **CLEAR** (the panic button): everything off air, DATA DELAYED off, camera to Program, empty-frame check | `scripts/clear_all.sh` |
| The rundown: keys 1–7 = the Classics at 3x; C = CLEAR; D = dry-run all; Q = quit | `scripts/rundown.sh` |
| Rundown keys without the menu, in order | `scripts/rundown.sh C 4 C` |

## Videos

| Video | Command | Length |
|---|---|---|
| Basketball: Game 7, then Kobe's 81 | `scripts/demo_basketball.sh` | about 2:10 |
| Football: Rams–Chiefs, then Super Bowl LI | `scripts/demo_football.sh` | about 3:35 |
| Baseball: World Series G1, then Ohtani's NLCS G4 | `scripts/demo_baseball.sh` | about 4:30 |
| Racing: Daytona 500 | `scripts/demo_racing.sh` | about 1:05 |
| Everything, in order | `scripts/demo.sh` | about 11 min |

`COUNTDOWN=0` before any of them skips the 3-second countdown. `BACKGROUND=0` runs them on plain black (no venue
photos, for overlays and keying); by default each Classic's title slate puts up its venue photo and CLEAR fades it out.

## Replays (each: `--dry-run` first; `--speed 1|2|3|5|20`; Ctrl+C stops, graphics keep what they show)

| Classic | Command | Options |
|---|---|---|
| 2016 NBA Finals Game 7 | `scripts/replay_g7.py --speed 3 --hold 11` | `--camera` |
| Kobe's 81 | `scripts/replay_shotchart.py --speed 3 --from 4` | `--from 1-4` |
| Rams 54, Chiefs 51 | `scripts/replay_rams_chiefs.py --jump --speed 3 --hold 11` | `--qb mahomes\|goff`, `--camera` |
| Super Bowl LI | `scripts/replay_sb51.py --jump --speed 3 --hold 11` | `--camera` |
| 2024 World Series G1 | `scripts/replay_ws_g1.py --jump --speed 3 --hold 11` | `--camera` |
| 2025 NLCS G4 (Ohtani) | `scripts/replay_nlcs_g4.py --highlights --speed 3 --hold 11` | `--jump`, `--camera` |
| 2016 Daytona 500 | `scripts/replay_daytona16.py --jump --speed 3` | `--camera` |

## One graphic by hand

Each `rc_<graphic>.sh` takes `path`, `delayed on|off` and `take in|out`, plus:

| Graphic | Update |
|---|---|
| Score bug | `scripts/rc_scorebug.sh update HAWKS 42 COMETS 39 "4:32" 2ND` |
| Lower third | `scripts/rc_lowerthird.sh update "HEADLINE" "Subtitle" "TAG" ""` |
| Stat card | `scripts/rc_statcard.sh update TITLE AWAY AWAYSUB "" HOME HOMESUB "" "LABEL\|away\|home" ...` |
| Ticker (scores) | `scripts/rc_ticker.sh update LABEL "LEAGUE\|away\|home\|status" ...` |
| Ticker (ON THIS DAY) | `scripts/on_this_day.py 02-05` prints the UpdateCrawl parameters for that Classic's date (`--list` for all) |
| Football bug | `scripts/rc_footballbug.sh state --at 4:01:56` (a Rams–Chiefs moment) or `update '{...}'` |
| Pass chart | `scripts/rc_passchart.sh state --qb goff --final` |
| QB duel | `scripts/rc_qbduel.sh state --final` |
| Baseball bug | `scripts/rc_baseballbug.sh state --before "Freddie Freeman"` or `update '{...}'` |
| Pitch sequence | `scripts/rc_pitchsequence.sh state --at "Freddie Freeman" --inning 10` |
| Spray chart | `scripts/rc_spraychart.sh state --team LAD --batter "Freddie Freeman"` |
| Leader tower | `scripts/rc_leadertower.sh state --final --page 3` |
| Photo finish | `scripts/rc_photofinish.sh state --top 2` |
| Left panel | `. scripts/rc_lib.sh; rc_call "$(find_actor CCLeftPanel)" UpdateLeftPanel "$(scripts/left_panel.py g7 --moment "THE SHOT")"` (also `kobe --period 3`, `rams/sb51/ws/ohtani --upto <play>`) |
| Title slate | `rc_call "$(find_actor CCSlate)" UpdateSlate "$(scripts/slates.py open sb51)"` (or `credits`), then `TakeIn` |

### Transforms (one card, two views of the same data)

| Chart | Call | Views |
|---|---|---|
| Shot chart | `rc_call "$(find_actor CCShotChart)" Transform '{"View": "Zones"}'` | `Shots` ↔ `Zones` (made/attempted by area) |
| Pass chart | `rc_call "$(find_actor CCPassChart)" Transform '{"View": "Depth"}'` | `Grid` ↔ `Depth` (short / medium / deep) |
| Spray chart | `rc_call "$(find_actor CCSprayChart)" Transform '{"View": "Totals"}'` | `Balls` ↔ `Totals` (by hit type) |
| Leader tower | `rc_call "$(find_actor CCLeaderTower)" Transform '{"View": "Finish"}'` | `Rows` → `Finish` (top rows fly into the photo finish) |

State printers, for building payloads: `scripts/g7.py`, `scripts/rams_chiefs.py`, `scripts/sb51.py`,
`scripts/ws_g1.py`, `scripts/nlcs_g4.py`, `scripts/daytona16.py`, `scripts/left_panel.py`, `scripts/slates.py` (each prints
its usage with no arguments).

## Camera (CC Camera Rig)

```bash
. scripts/rc_lib.sh; rc_call "$(find_actor CCCameraRig)" CameraMove '{"Preset": "PushIn", "Focus": "CCLowerThird_1"}'
```

Presets: `PushIn` (toward an on-air graphic, or the frame centre with `""`), `OrbitCourt` (shot chart on air),
`Program` (straight back). `CLEAR` also sends it to Program.

Background photo by hand (credit bottom right), and back to black:

```bash
. scripts/rc_lib.sh; rc_call "$(find_actor CCCameraRig)" SetBackground "$(python3 -I scripts/backgrounds.py args kobe)"
```

```bash
. scripts/rc_lib.sh; rc_call "$(find_actor CCCameraRig)" ClearBackground '{}'
```

Team colours by hand: `SetTeamAccent` with `python3 -I scripts/team_colors.py accent LAL` on any graphic;
`SetTeamColors` with `python3 -I scripts/team_colors.py stripes TOR LAL` on the score bug. CLEAR resets both.

## Checks

| Check | Command |
|---|---|
| A frame through ProgramCamera holds exactly these graphics | `scripts/check_frame.sh <name> CCScoreBug CCTicker` (or `none`) |
| Moving text stays sharp (crawl, rolls, card, lower third, the four transforms) | `scripts/test_motion.sh` |
| Every graphic's test | `scripts/test_<graphic>.sh` (scorebug, ticker, crawl, lowerthird, statcard, shotchart, footballbug, qbduel, passchart, baseballbug, pitchsequence, spraychart, leadertower, photofinish, slate, leftpanel, transform, slots, textpixels, textsize, camera, teamcolors, background) |
| Four on air, no overlaps, title safe, no empty plate, nothing too small | `scripts/test_slots.sh` (a full page, frame-checked) |
| Ground truth of each Classic's data | `scripts/verify_g7.py`, `verify_rams_chiefs.py`, `verify_sb51.py`, `verify_ws_g1.py`, `verify_nlcs_g4.py`, `verify_daytona16.py`, `verify_on_this_day.py`, `left_panel.py check`, `slates.py check`, `team_colors.py check`, `backgrounds.py check` |
| On-air team codes | `scripts/test_onair_codes.py` |

## Before committing

```bash
git checkout -- Config/DefaultEngine.ini
```

Unreal adds a `SecurityToken=` line on launch; it never goes in a commit.
