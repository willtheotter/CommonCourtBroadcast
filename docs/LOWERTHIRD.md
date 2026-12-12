# CC Lower Third (C++)

A lower third built entirely in code (`ACCLowerThird`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
after the web app's `lower-third` template. Driven over Remote Control on `127.0.0.1:30010`.

```
   ┌──┬──────────────────────────────────────────┐
   │▌ │ [LIVE]  HAWKS 42 - COMETS 39              │  top strip 88 px, Panel #0E121A
   │▌ ├──────────────────────────────────────────┤
   │▌ │ Second quarter, 4:32 remaining  DATA DELAYED │  bottom strip 52 px, Panel Deep #06080C
   └──┴──────────────────────────────────────────┘
   accent bar 10 px                     plate width follows the text, max 1100 px
```

- **Source:** `Source/CommonCourtBroadcast/CCLowerThird.h/.cpp`
- **Box:** 1100×140 px, actor origin at the box centre. The plate is anchored bottom-left inside it, so
  the one-line version (no subtitle) sits on the same bottom edge.
- **Text:** headline 64 (Text `#F5F7FA`), subtitle 30 (Text Dim `#AEB7C4`), tag 22 on an accent chip with
  dark or light ink (whichever contrasts better), DATA DELAYED 18 in `#E0A100`. No logo, by design.
- **Width:** measured from the text (`PadLeft 24 + [tag + 18] + headline + PadRight 36`, or the subtitle row
  if wider), at least 320 px, at most the box. A line that still doesn't fit after trimming is narrowed.
- **Take in / out:** staged over 0.45 s: the accent bar grows up (0–40 %), the plates grow right from it
  (20–80 %), then the text unfolds (55–100 %). Take out runs the same stages backwards.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateLowerThird` | `Headline`, `Subtitle`, `Tag`, `AccentColor` (all strings) | One atomic update. Spaces at the ends are trimmed. **Headline** is required: an empty one is refused and logged, and nothing changes. Over-long text is cut to 32 / 56 / 10 characters with a `LogCCLowerThird` warning. **AccentColor** is `#RRGGBB` (or `#RGB`), or `""` for the palette amber; a value that isn't hex, or that the tag ink can't reach 4.5:1 contrast on, falls back to amber with a warning; under 1.5:1 against the panel only warns. |
| `SetDataDelayed` | `bDelayed` | `true`: holds what's shown and adds DATA DELAYED to the bottom row; updates are stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

```bash
scripts/rc_lowerthird.sh path
scripts/rc_lowerthird.sh update "HAWKS 42 - COMETS 39" "Second quarter, 4:32 remaining" "LIVE" ""
scripts/rc_lowerthird.sh delayed on|off
scripts/rc_lowerthird.sh take in|out
```

Read-only properties for checks: `ShownHeadline`, `ShownSubtitle`, `ShownTag`, `ShownAccent` (what is
drawn), `HeadlineValue` etc. (latest received), `CurrentPlateWidth`, `bOnAir`, `bDataDelayed`.

## Setup (once)

**1. Place the actor** (after building and opening the project):

1. In the main toolbar press the **Add (+ cube)** button → **Place Actors** panel, or **Window → Place Actors**.
2. Search **CC Lower Third** and drag it into the viewport.
3. In **Details → Transform**, set **Location** to `X -150, Y 100, Z -723` and **Rotation** to `X 0, Y 0, Z -90`.
   That lines it up with the score bug as on the web's 1920×1080 canvas: same left edge, 870 px lower.
4. **File → Save Current Level** (Ctrl/Cmd+S).
5. The actor is usually named `CCLowerThird_0`; the scripts find it by name (or set `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
press **+** per row, Allow Child Classes unticked; the full list and steps are in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCLowerThird` | `UpdateLowerThird` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `TakeOut` |

## Test

With Unreal open, level `Main` loaded and the actor placed:

```bash
scripts/test_lowerthird.sh
```

Nine states, 3 s apart (`DELAY=5` to slow down). After each it reads the values back; at the end it
checks the editor log, and prints `PASS`, or `FAILED: n check(s)` with exit code 1.

### What you should see

| Step | Viewport | Output Log |
|---|---|---|
| 1 | The lower third un-builds (text folds, plates shrink to the bar, bar drops), stays empty for ~1 s, then builds back as **HAWKS AT COMETS** / *Tip-off from the Arena* | `LogCCGraphics: …TakeOut`, `off air`, `TakeIn`, `on air` |
| 2 | Amber **LIVE** chip with dark text, then **HAWKS 42 - COMETS 39**; subtitle *Second quarter, 4:32 remaining*; plate widens to fit | none |
| 3 | One line only: **HALFTIME**, bottom strip gone, plate visibly narrower, its bottom edge in the same place | none |
| 4 | **NORTHERN TERRITORY THUNDERBIRDS** (cut at 32 chars), light-blue bar and **RUN** chip, plate at full 1100 px width, headline narrowed to fit | Warning: `Headline "NORTHERN TERRITORY THUNDERBIRDS ON A 12-0 RUN" is 45 characters; trimmed to "NORTHERN TERRITORY THUNDERBIRDS"` |
| 5 | **COMETS TIMEOUT** with a **TIMEOUT** chip; the bar and chip are amber again, not grey | Warning: `AccentColor "#777777": tag text contrast 4.48:1 is below 4.5:1; using the palette accent #F2B705.` |
| 6 | Nothing changes | Warning: `UpdateLowerThird refused: Headline is empty; keeping the current values.` |
| 7 | **DATA DELAYED** in amber appears after the subtitle; headline, tag and subtitle stay as in step 5 | `SetDataDelayed(true)`, then `UpdateLowerThird received while data is delayed…` |
| 8 | DATA DELAYED goes; **FINAL 3Q** chip, **HAWKS 58 - COMETS 51**, *End of third quarter* appear together | `SetDataDelayed(false)` |
| 9 | Staged CLEAR (text, plates, bar), then staged TAKE (bar, plates, text), each about half a second | `TakeOut` … `off air`, `TakeIn` … `on air` |

## Known limits

- **Width is measured from the font.** With no Font set (here or in Project Settings) the engine default
  font is measured, and the plate fits that font.
- **No rounded corners.** The web plate has 4 px corners; these are square slabs.
- **No fade.** Text unfolds vertically instead (opaque materials; see [GRAPHICS.md](GRAPHICS.md#why-a-wipe-not-a-fade)).
- **Characters the font lacks** draw as nothing. The test only uses ASCII.
