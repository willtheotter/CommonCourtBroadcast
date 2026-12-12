# CC Ticker (C++)

A bottom score ticker built entirely in code (`ACCTicker`, on `ACCGraphicBase`: see [GRAPHICS.md](GRAPHICS.md)),
after the web app's `ticker` template. Driven over Remote Control on `127.0.0.1:30010`.

```
┌────────┬────────────────────────────────────────────────────────────────────────────────┬──┐
│ SCORES │  NBA  HBR 58  SMT 61  3RD 6:44 │  NFL  RDG 17  BAY 13  3RD 7:02 │  MLS  EPT 1 …  │  │ ← crawls left
└────────┴────────────────────────────────────────────────────────────────────────────────┴──┘
 label block (accent, ink #0B0D10,                     crawl window                       end cap
 label 24, DATA DELAYED 11 under it)                                                      (panel colour)
```

- **Source:** `Source/CommonCourtBroadcast/CCTicker.h/.cpp`
- **Box:** 1728×56 (canvas x 96, y 966), panel colour. Label block at least 150 wide, 22 padding.
- **Items:** league tag 18 in accent (only where the league changes), teams 28, status 18 dim,
  a 2×24 separator after each; 26 before each item, 14 between parts. As the web.
- **Crawl:** 110 px/s to the left, looping seamlessly. One running offset: an update keeps the crawl where
  it is (the offset wraps to the new loop width) and never sends it back to the start.
- **Clean edges without a clip material:** the crawl is laid out letter by letter from a pool of 256 text
  components. A letter is drawn only while part of it is inside the crawl window and none of it is past the
  ticker's right edge. The opaque label block covers letters leaving on the left; a panel-coloured end cap,
  as wide as the widest letter, covers letters arriving on the right. So letters appear and disappear behind
  them and the crawl looks cut at both edges. The cap is the panel's colour, so it doesn't show.
- **Take in / out:** wipe and slide up, 0.4 s (web: slide-up, 400 ms).
- **DATA DELAYED:** caption under the label; statuses dim (40% toward the panel, the web's 60% opacity);
  updates are held. The crawl keeps moving.

## Remote functions

| Function | Parameters | Rules |
|---|---|---|
| `UpdateTicker` | `Label` (string), `Items` (array of `"LEAGUE\|away\|home\|status"`, e.g. `"NBA\|HBR 58\|SMT 61\|3RD 6:44"`; status may be empty) | One atomic update, items in the order given. **Refused** (logged, nothing changes) if `Label` is empty or no item is usable. An item that isn't four parts, has an empty league or team, or is over 40 characters is **dropped with a warning**: scores are never cut. Past 40 items the rest are dropped with a warning. `Label` over 10 characters is trimmed with a warning. |
| `SetDataDelayed` | `bDelayed` | `true`: caption under the label, statuses dim, updates stored. `false`: the latest update appears. |
| `TakeIn` / `TakeOut` | none | TAKE / CLEAR, animated. Updates sent off air are kept (PREVIEW). |

Read-only properties for checks: `ShownLabel`, `ShownItems`, `LoopWidth`, `CrawlOffset`, `LabelBlockWidth`,
`VisibleGlyphs`, `CrawlMinX` / `CrawlMaxX` (the drawn letters' extent, px from the ticker's left),
`GlyphsDropped` (should stay 0), the latest received `LabelValue` / `ItemsValue`, `bOnAir`, `bDataDelayed`.

```bash
scripts/rc_ticker.sh update SCORES "NBA|HBR 58|SMT 61|3RD 6:44" "NFL|RDG 17|BAY 13|3RD 7:02" "MLS|EPT 1|LKS 1|HALF"
```

```bash
scripts/rc_ticker.sh take out
```

## Setup (once)

**1. Place the actor:**

1. **Window → Place Actors**, search **CC Ticker**, drag it into the viewport.
2. **Details → Transform**: **Location** `X -464, Y 100, Z -847`, **Rotation** `X 0, Y 0, Z -90`.
   That's the web canvas position (box at 96, 966), relative to the score bug. Nothing else sits there.
3. **File → Save Current Level**. It's usually named `CCTicker_0` or `_1` (the scripts find it, or set `OBJECT_PATH`).

**2. Allowlist** (Project Settings → Plugins → Remote Control → Custom Allowed Remote Function Calls,
**+** per row, Allow Child Classes unticked; steps in [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist)):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCTicker` | `UpdateTicker` |
| `/Script/CommonCourtBroadcast.CCTicker` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCTicker` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCTicker` | `TakeOut` |

## Test

```bash
scripts/test_ticker.sh
```

Eleven states, 3 s apart (`DELAY=5` to slow down). The games are the web app's own fictional demo games
(Harbor at Summit, Ridgeview at Bayport, Eastport at Lakeside), in its item format; the limit cases are
marked test text. It reads values back, measures the crawl, checks the editor log, and prints `PASS` or
`FAILED: n check(s)`. **Keep Unreal in front while it runs:** in the background the editor drops its frame
rate, and since each frame's step is capped at 0.1 s (as on the web) the crawl slows and step 2 fails.

### What you should see

| Step | Viewport | Output Log (`LogCCTicker`) |
|---|---|---|
| 1 | Ticker slides down out; ~1 s later slides up: **SCORES** block, then NBA HBR 58 SMT 61 3RD 6:44, NFL…, MLS… crawling left | TakeOut / off air / TakeIn / on air |
| 2 | Crawl keeps moving at a steady pace (~220 px in 2 s) | none |
| 3 | HBR 66 SMT 70, BAY 20 appear **without the crawl jumping** | none |
| 4 | Letters slide out under the SCORES block and in from the right edge; nothing hangs past either end | none |
| 5 | Label reads **AROUND THE**, block wider | Warning: `Label "AROUND THE LEAGUE" is 17 characters; trimmed to "AROUND THE" (MaxLabelLength = 10).` |
| 6 | Back to **SCORES**; same three games | Warnings: `Item 1 "NBA\|HBR 66\|SMT 70" is not LEAGUE\|away\|home\|status; dropped…`, `Item 3 … has an empty league or team…`, `Item 5 … is 47 characters, over 40…` |
| 7 | A much longer crawl (40 items, the three games repeated) | Warning: `5 more item(s) sent than fit; only the first 40 crawl.` |
| 8 | Nothing changes, then back to the three games | `UpdateTicker refused: Label is empty…`, `UpdateTicker refused: none of the 2 item(s) is usable…` |
| 9 | **DATA DELAYED** under SCORES, statuses dimmer; scores stay | `UpdateTicker received while data is delayed…` |
| 10 | Caption goes; **FINAL/OT**, FINAL, FINAL appear; crawl in place | `SetDataDelayed(false)` |
| 11 | Slides down out, then up; crawl moving again | TakeOut … off air, TakeIn … on air |

## Known limits

- **Letter spacing from the font's own glyph table**: each letter is its own text component, placed at the advance
  a Text Render string would use (glyph cell width × text size ÷ the font's tallest glyph, plus the font's
  kerning). The advances are measured again whenever the font changes, even while the ticker runs (a reimport).
  `scripts/test_textpixels.sh` fails if letters in the crawl overlap.
  Pairs like "AV" sit a touch wider than in one string. Digits and capitals, which make up the crawl, are
  barely affected.
- **Crawl speed follows the editor's frame rate below 10 fps** (each step is capped at 0.1 s).
- **256 letters at once**: about 1,500 px of window needs ~150. If ever exceeded, letters are skipped and a
  warning is logged (`GlyphsDropped` > 0).
- **No fade** (opaque materials; see [GRAPHICS.md](GRAPHICS.md#why-a-wipe-not-a-fade)).
