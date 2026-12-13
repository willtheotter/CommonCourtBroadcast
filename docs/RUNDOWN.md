# CLEAR and the rundown

## CLEAR: `scripts/clear_all.sh`

The panic button, and the first, between-segment and last step of every video:

1. every graphic off air (TakeOut on all thirteen; an actor that isn't placed is skipped and named);
2. DATA DELAYED off on all of them;
3. the camera back to Program (CC Camera Rig, [CAMERA.md](CAMERA.md)), at once, even mid-move;
4. a frame through ProgramCamera ([FRAME.md](FRAME.md)) that must hold nothing: no graphic on air, nothing of an
   off-air graphic rendering, no stray ink.

```bash
scripts/clear_all.sh
```

It prints `CLEAR: 13 graphics off air, DATA DELAYED off, camera on Program; frame empty (Saved/CCChecks/clear.png).`
and exits 0, or names what was refused or what's still in the frame and exits 1. `scripts/clear_all.sh <name>`
saves the frame under another name.

## The rundown: `scripts/rundown.sh`

One key per item. Replays run at 5x with key moments held 7 s.

| Key | Item |
|---|---|
| 1 | Game 7, 2016 NBA Finals: the 4th quarter ([G7.md](G7.md)) |
| 2 | Kobe's 81: the 4th quarter ([SHOTCHART.md](SHOTCHART.md)) |
| 3 | Rams 54, Chiefs 51: from Q4 2:55 ([RAMS_CHIEFS.md](RAMS_CHIEFS.md)) |
| 4 | Super Bowl LI: from the tying drive, through OT ([SUPER_BOWL_51.md](SUPER_BOWL_51.md)) |
| 5 | World Series 2024 Game 1: the bottom of the 10th ([WS_G1.md](WS_G1.md)) |
| 6 | Ohtani, 2025 NLCS Game 4: highlights ([NLCS_G4.md](NLCS_G4.md)) |
| 7 | Daytona 500, 2016: the last lap ([DAYTONA16.md](DAYTONA16.md)) |
| C | CLEAR (above) |
| D | dry-run every replay (no Unreal needed) |
| Q | quit |

```bash
scripts/rundown.sh
```

Ctrl+C stops the item that's running (the graphics keep what they show) and returns to the menu. Keys can also be
given as arguments, run in order without the menu, stopping at the first failure:

```bash
scripts/rundown.sh C 7 C
```
