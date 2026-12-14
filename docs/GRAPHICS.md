# CC graphics: shared base

Every broadcast graphic in this project is a C++ actor derived from `ACCGraphicBase`
(`Source/CommonCourtBroadcast/CCGraphicBase.*`). The base gives all of them the same look, the same
DATA DELAYED rule and the same on/off-air transitions. The score bug ([SCOREBUG.md](SCOREBUG.md)), the
lower third ([LOWERTHIRD.md](LOWERTHIRD.md)) the stat card ([STATCARD.md](STATCARD.md)), the
shot chart ([SHOTCHART.md](SHOTCHART.md)) and the ticker ([TICKER.md](TICKER.md)) are built on it.

## What the base provides

| | |
|---|---|
| **Palette and look, in one place** | Project Settings → Project → **Common Court Graphics** (`UCCGraphicsSettings`, saved to `Config/DefaultGame.ini`): the palette, Default Font and Default Shape Material. A graphic's own Font / Shape Material, when set, wins over the default. Changing a setting redraws every placed graphic. |
| **Palette values** | The web app's (`palette.ts`): Panel `#0E121A`, Panel Deep `#06080C`, Panel Alt `#181B23` (alternate rows), Edge `#30333A`, Text `#F5F7FA`, Text Dim `#AEB7C4`, Accent `#F2B705`, Neutral Team `#5A6472`, Delayed `#E0A100`, Miss `#C9D1DC`, Court Line `#56575A`, Ink Dark `#0B0D10`, Ink Light `#FFFFFF`. `CCColor::ReadableOn()` picks dark or light ink by WCAG contrast, as `color.ts` does. |
| **`SetDataDelayed(bool)`** | `true`: everything on screen is held and the graphic shows its delayed treatment; updates that arrive are stored, not shown. `false`: the latest stored values appear. Logged as `LogCCGraphics: <actor>: SetDataDelayed(...)`. |
| **`TakeIn()` / `TakeOut()`** | TAKE and CLEAR. Animated on the core ticker, so they play in the editor viewport without Play. Calling one during the other reverses smoothly from where it is. Values are kept off air, so a graphic can be updated off air (PREVIEW) and then taken. Logged as `TakeIn` / `TakeOut`, then `on air` / `off air` when the move finishes. Both have buttons in the Details panel. |
| **Per-frame animation** | `StartAnimation()` calls the graphic's `TickAnimation()` every frame (editor viewport included) until it returns false. The stat card uses it for its change underlines, the shot chart for its pop-ins. |
| **Transition settings** (Details → Graphic → Transition) | `bOnAir` (ticking it cuts on/off without animation; not saved, so every graphic opens off air: tick it, or TAKE, to see a graphic you've just placed), `TransitionSeconds` (default 0.4 s), `TransitionStyle` (`WipeAndSlide` / `Wipe` / `Cut` / `Staged`: the graphic animates its own parts, as the lower third does), `TransitionDirection` (`Up`: grows from the bottom edge; `FromLeft`: grows from the left edge), `SlideDistance` (40 px). Easing is cubic out on the way in and cubic in on the way out, as on the web. |

| **3D swing (cards and tower)** | Graphics in the card and tower slots swing in on a vertical hinge at their outer edge (the edge nearer the frame): from `SwingAngle` (75°) and `SwingDepth` (260 px) back, over `SwingSeconds` (0.7 s, or `TransitionSeconds` if longer), and out the same way. Staged cards (stat card, shot chart) still stage their own parts inside the swing. `bSwingIn3D` off brings back the wipe. |
| **Rows one after another** | While a card swings in, its parts appear row by row, top to bottom (`bStaggerRows`): a part's row is where its centre sits in the box; the plate and anything taller than half the box come in with the card. When the swing ends, the graphic's own layout decides what is visible again. |
| **Light sweep** | On TakeIn a lighter band (`SweepWidth` 110 px, `SweepStrength` 1.5% toward white) crosses each plate once, left to right, over `SweepSeconds` (0.6 s), starting `SweepDelay` (60%) of the way through the move in. It runs above the plate and below every block and letter on it, so no text is ever covered; it stops if the graphic is taken out. `bLightSweep` off turns it off. Plates sit one layer step further back than layer 0 so the band has a full step on each side (closer spacing loses to depth precision at the camera's distance). |
| **Rolling scores** | When a score changes while its bug is fully on air (score bug, football bug, baseball bug), the old value slides up a short way and fades into its box's colour, gone by half way, while the new value rises in from below and fades up, over `RollSeconds` (0.35 s). Neither leaves its row. Off air or mid-transition, the new value simply shows. `bRollScores` off turns it off. The read-back values (`ShownHomeScore` etc.) change at once. |
| **Plates with depth** | Every box on layer 0 (each graphic's plate and strips) gets an edge slab behind it, `PlateDepth` (10 px) deep, the plate's colour darkened to `PlateEdgeShade` (0.6), so a turning plate reads as a solid slab; seen straight on it shows as a thin darker edge toward the frame's centre. The slabs are made at runtime and never saved (no level change). |

### Why a wipe, not a fade

The shape material and the engine's UnlitText are opaque, so they can't fade. The transition grows the
graphic from its anchored edge (and slides it in) instead. A true fade would need translucent versions
of both materials with an opacity parameter.

## Slots

The screen has six slots (the web app's four plus `left` and `slate`) and one graphic per slot is on air:

| Slot | Graphics |
|---|---|
| `bug` | score bug |
| `lower-third` | lower third |
| `card` | stat card, shot chart |
| `ticker` | ticker |
| `left` | leader tower (racing) or the left panel (every other Classic: key moments, points by quarter, touchdowns, the comeback, the line score, Ohtani by inning; [scripts/left_panel.py](../scripts/left_panel.py)), at 96,256, 400x476: under the bug, ending at y 732, above the lower third (740) |
| `credit-strip` | the credit strip above the ticker (spawned at runtime, never placed; see [Credit strip](#credit-strip)) |
| `slate` | slate: a full-frame title card before each Classic and the end card with every data credit (1728x972, the whole title-safe area, so TakeIn is refused while anything else is on air) |

- **TakeIn takes the slot's other graphic out first**, and logs it:
  `CCShotChart_1: TakeIn takes CCStatCard_1 out of slot card`. That one **cuts** out (`TakeOut (cut)`, no
  out-animation), so nothing of it shows through the incoming graphic in the same spot.
- **Off air, nothing renders**: once a graphic is off air (TakeOut finished, or cut), every part of it, text,
  boxes, markers and court lines, is hidden, not faded. A part saved in the level hanging off the actor's root
  instead of `Content` is re-attached when the graphic is built, with a warning
  (`… was attached to Root, not Content; re-attached (save the level to keep it).`).
- **TakeIn is refused if the graphic would overlap an on-air graphic in another slot** (logged as an error,
  nothing changes): `CCStatCard_1: TakeIn refused: it would overlap CCScoreBug_1 (slot bug), which is on air.`
  Clear the other one first, or move one of them. The placements in the docs never overlap.
- **TakeIn is refused if the graphic faces away from ProgramCamera** (Rotation Z not −90): the camera would
  see the back of the plate and none of the one-sided text, lines or markers, mirrored.
  `CCShotChart_1: TakeIn refused: it faces away from the camera (Rotation P=0 Y=90 R=0); set Details > Transform > Rotation Z to -90 and save the level.`
  The demo and the replay scripts read `LastTakeIn` after every TakeIn and stop on a refusal.
- **Title safe**: a graphic outside the 96 / 54 px margins gets a warning when taken in.
- Read-backs: `Slot`, `CanvasRect` (`"x,y,w,h"` on the 1920×1080 canvas, from the actor's own transform; the
  shot chart's includes its REPLAY tag), `bInTitleSafe`, `bFacesCamera`, `LastTakeIn` (`on air`, `on air (took
  X out of slot card)`, `refused: overlaps X` or `refused: faces away from the camera`).

The canvas sits on the plane Y = 100: canvas (x, y) is world `X = 496 − x`, `Z = 147 − y`.

`scripts/test_slots.sh` checks each graphic's slot, rectangle, title safe and facing, every handover in the card
slot (all seven) and the bug slot (all three), the tower, and all slots on air together with no overlap. The refusal needs an actor moved onto another, so check it by hand:

1. Take the score bug on air: `scripts/rc_scorebug.sh take in`.
2. In the editor, select `CCStatCard_1` and set **Location** to the score bug's, `X 0, Y 100, Z 0`.
3. `scripts/rc_statcard.sh take in`: the stat card stays off air and the Output Log shows
   `LogCCGraphics: Error: CCStatCard_1: TakeIn refused: it would overlap CCScoreBug_1 (slot bug), which is on air.`
4. **Ctrl+Z** to put the stat card back (`X -1008, Y 100, Z -323`).

## Remote Control allowlist

Unreal matches **Custom Allowed Remote Function Calls** by the object's own class and the function
name. So inherited functions (`SetDataDelayed`, `TakeIn`, `TakeOut`) are listed for each graphic class,
with **Allow Child Classes** off. **Allow Any Remote Function Call** stays off.

Current list (all `bAllowChildClasses=False`):

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCScoreBug` | `UpdateScoreBug` |
| `/Script/CommonCourtBroadcast.CCScoreBug` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCScoreBug` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCScoreBug` | `TakeOut` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `UpdateLowerThird` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCLowerThird` | `TakeOut` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `UpdateStatCard` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCStatCard` | `TakeOut` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `UpdateShotChart` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCShotChart` | `TakeOut` |
| `/Script/CommonCourtBroadcast.CCTicker` | `UpdateTicker` |
| `/Script/CommonCourtBroadcast.CCTicker` | `UpdateCrawl` |
| `/Script/CommonCourtBroadcast.CCTicker` | `SetDataDelayed` |
| `/Script/CommonCourtBroadcast.CCTicker` | `TakeIn` |
| `/Script/CommonCourtBroadcast.CCTicker` | `TakeOut` |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `CameraMove` ([CAMERA.md](CAMERA.md)) |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `Program` |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `SetBackground` (the background photo, [CAMERA.md](CAMERA.md)) |
| `/Script/CommonCourtBroadcast.CCCameraRig` | `ClearBackground` |
| each of the fourteen graphic classes but CCSlate (CCScoreBug, CCTicker, CCLowerThird, CCStatCard, CCShotChart, CCFootballBug, CCQBDuel, CCPassChart, CCBaseballBug, CCPitchSequence, CCSprayChart, CCLeaderTower, CCPhotoFinish, CCLeftPanel) | `SetCredit` ([Credit strip](#credit-strip)) |

The pixel check (`scripts/test_textpixels.sh`) calls one static function on the class default object
`/Script/CommonCourtBroadcast.Default__CCFrameCheck`; its row:

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCFrameCheck` | `CheckProgramText` |
| `/Script/CommonCourtBroadcast.CCFrameCheck` | `StartMotionCapture` (the motion check, [FRAME.md](FRAME.md) E) |

It only renders a frame through `ProgramCamera`, writes it to the fixed path `Saved/CCChecks/program.png` and
returns measurements; it takes no paths or text from the caller.

`Config/DefaultRemoteControl.ini` holds the same entries, but your per-user
`Saved/Config/MacEditor/RemoteControl.ini` overrides it, so add them in the editor:

1. **Edit → Project Settings → Plugins → Remote Control**.
2. Find **Custom Allowed Remote Function Calls** and press **+** once per new row.
3. For each row: **Class Path** = the class from the table (pick e.g. *CCScoreBug* in the class picker), **Function Name** = tick it and type the name, **Allow Child Classes** = unticked.
4. Check **Allow Any Remote Function Call** is still unticked. Settings save on their own.

## Team colours

`SetTeamAccent(Bar, Ink)` on any graphic replaces the palette accent: Bar for bars, edges, highlights and markers
(at least 3:1 against the panel), Ink where the accent is text (at least 4.5:1); both empty = the palette accent.
`SetTeamColors(AwayColor, HomeColor)` puts team stripes on the basketball score bug. The values come from
data/team_colors.json (each team's Wikipedia infobox at a fixed revision; `scripts/team_colors.py accent LAL`,
`stripes TOR LAL`, `bar KC`), lightened where a listed colour is under the floor. Under the floor is refused.
CLEAR resets both. Test: `scripts/test_teamcolors.sh`.

## Background photos

`CCCameraRig SetBackground(File, Credit)` puts a venue or city photo behind every graphic (data/backgrounds.json;
`scripts/backgrounds.py args kobe` gives both values). The first call spawns a **CC Backdrop**, transient, so the
level never changes: the photo is loaded only from `data/backgrounds/` (a plain file name; a path is refused),
scaled to 1280 px, blurred (three box passes) and darkened to 42 %, and drawn unlit far behind the graphics plane,
large enough to cover the frame through the drift, a push-in and the court orbit. It fades up from black over
1.2 s and drifts a few pixels (within 2 % of the frame, a 40 s cycle). Its credit, "Photo: <author>, Wikimedia
Commons, <licence>", is listed in the [credit strip](#credit-strip) (backdrop slot: never blocks a graphic); a
slate carries it as a line instead. `ClearBackground()` fades it to black; CLEAR does the same. The frame check captures
twice when a photo is up: with it for every string's legibility and the photo's brightness (mean luma at most 70,
brightest 140), without it for stray ink, empty plates and off-air graphics. Test: `scripts/test_background.sh`.

## Credit strip

One strip above the ticker lists every credit that applies to what is on screen, in the ticker's style (caps,
Barlow Condensed, 24 px): the data credit of every graphic on air and the background's credit, each once,
separated by `·`. Retrosheet's notice, when on air, has the first line to itself, in full and in the brighter text
colour. The strip is 1728 px wide at x 96 and grows up from y 960 (6 px above the ticker): 40 px for one line, 66
for two, 92 for three (868 to 960). The lower third (740 to 860), the left slot (256 to 732) and the tall charts
(56 to 860) sit clear of it. It goes off under a slate (the slate carries its credits as lines) and whenever
nothing on air has a credit. It is never placed: the first graphic taken on air (or the first background) spawns
a transient CC Credit Strip; it has no remote functions of its own.

Where a graphic's credit comes from: its update's Credit where it has one (left panel, QB duel, pass chart, pitch
card, spray chart, leader tower, photo finish, the ticker's crawl), otherwise `SetCredit(Credit)` on the graphic
(up to three credits, one per line, each at most 200 characters; never cut, so longer is refused). The demos set
each segment's credits from [scripts/credits.py](../scripts/credits.py); CLEAR sets them all to "". Cards no longer
draw credits themselves. Read-backs on the strip: `ShownCredits` (" | " between), `ShownLines`, `Overflow`
(credits that didn't fit three lines; logged as an error, and the frame check fails). The frame check also lists
each on-air graphic's credit and fails one that isn't in the strip, and (in the demos, `CC_REQUIRE_CREDITS=1`) a
graphic on air with no credit at all. `scripts/credits.py check` measures every credit at 24 px from the font file
([scripts/textwidth.py](../scripts/textwidth.py)). Test: `scripts/test_creditstrip.sh`.

## Left panel

One graphic for each Classic's running story (CC Left Panel, `UpdateLeftPanel(Kicker, Title, Rows, Latest, Tag,
Credit)`): up to 8 rows of `label|value|note|bar`; a row with no value yet shows only its label, dim (filling in as it
happens; the read-back gives "—"); the newest row gets an accent bar; the data's credit is drawn in full on up to four 15 px lines (the
Retrosheet notice takes four, which leaves room for 7 rows). Refused: empty title or credit, no rows or more than
fit, a row without a label, a bar outside 0-1, Latest out of range, a credit that would need cutting. The replays
update it as the game goes (scripts/left_panel.py builds each state from the data file; `check` verifies the finals).
Allowlist rows: `UpdateLeftPanel`, `SetDataDelayed`, `TakeIn`, `TakeOut` on `CCLeftPanel`. Test:
`scripts/test_leftpanel.sh` (four on air per Classic, plus a lower third; the shared slot; refusals).

## Transforms: two views of the same data

Four graphics animate between two views of the data they already show (a morph, never a cut); the second view is
computed from the same rows as the first, so its numbers add up to it. Call `Transform` with the view's name; an
unknown name is refused (logged, nothing changes). Off air the view changes at once; CLEAR puts every chart back to
its first view.

| Graphic | Views | What moves |
|---|---|---|
| Shot chart | `Shots` ↔ `Zones` | each marker glides to its area's spot and shrinks away while a ring grows there and the area's made/attempted counts up: RIM (within 4 ft), PAINT, MID-RANGE, LEFT / RIGHT CORNER 3, ABOVE THE BREAK 3 (add up to FG); the legend switches to the area key halfway |
| Pass chart | `Grid` ↔ `Depth` | each air-yards band's zones widen into one: SHORT (behind and 0-9), MEDIUM (10-19), DEEP (20+); markers move into the band's rows; the middle numbers count from the zone's to the band's (add up to the zones) |
| Spray chart | `Balls` ↔ `Totals` | every ball flies off the field into its hit type's column (1B, 2B, 3B, HR, OUT), four wide; each column's count counts up |
| Leader tower | `Rows` → `Finish` | the photo finish card comes in with its rows held back, the tower's top rows (number, plate, driver) glide across and grow into the card's rows, the card takes over and the tower goes out; refused unless the card's rows are the tower's first rows (position and car) |

Read-backs: `CurrentView`, `ViewAmount` (0-1), and `ShownZones` / `ShownDepth` / `ShownTypeTotals`. Allowlist rows
(all `bAllowChildClasses=False`): `Transform` on `CCShotChart`, `CCPassChart`, `CCSprayChart`, `CCLeaderTower`.
The frame check reports the tower's rows inside the card mid-flight as a hand-off (`@handoff`), not an overlap.
Tests: `scripts/test_transform.sh` (sums, frames mid-way and at the end, refusals) and steps 5-8 of
`scripts/test_motion.sh` (no smearing or doubling during each transform; text size mid-transform).

## Setting the default look once (optional)

The score bug already has its Font and Shape Material set on the actor. To set them once for every
new graphic:

1. **Edit → Project Settings → Project → Common Court Graphics**.
2. **Look → Default Font**: the same Offline, distance-field font the score bug uses.
3. **Look → Default Shape Material**: `M_CC_Unlit`.

## Writing a new graphic

Derive from `ACCGraphicBase` and:

1. In the constructor, create parts with `MakeBox(...)` / `MakeText(...)` (they attach under `Content`) and set `TransitionDirection`.
2. Override `GetGraphicSize()`, `ApplyLook()`, `ApplyLayout()` (use `PlaceBox` / `PlaceText`), `CommitLatestToShown()` and `RefreshContent()`.
3. Write one atomic `UpdateX(...)` UFUNCTION: trim each input with `TrimToLength` and log a warning in the graphic's own log category; store the latest values; then `if (!bDataDelayed) CommitLatestToShown();` and `RefreshContent()`.
4. Add allowlist rows for `UpdateX`, `SetDataDelayed`, `TakeIn` and `TakeOut` on the new class.

## Scripts

`scripts/rc_lib.sh` holds the shared helpers for the newer scripts: it finds a placed actor by name
(`CCLowerThird`, `CCLowerThird_0` … `_9`, or `OBJECT_PATH`), calls allowlisted functions, reads
properties back and checks the editor log.

`scripts/demo.sh` takes every graphic on air, updates it and takes it off in about 6 minutes, with a frame check
after each sport, for a screen recording (timeline in the [README](../README.md#demo)).

## Known limits

- **The editor throttles in the background.** With *Use Less CPU when in Background* on (Editor Preferences → General → Performance), transitions run slowly while the editor window isn't focused. They still finish in the right state.
- **No clipping.** Text Render can't be clipped, so a graphic grows into place rather than sliding out from behind a mask.
