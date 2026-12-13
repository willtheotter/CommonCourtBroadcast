# Clean broadcast frame

How level `Main` becomes a clean program output: every graphic unlit, in Barlow Condensed, on a solid black
background, seen through one 16:9 Cine Camera that frames the web app's 1920×1080 canvas with all graphics
inside title safe (96 px left/right, 54 px top/bottom).

Everything here is done by hand in the editor, in this order. Do **A** before **B**: until the graphics have an
unlit material, deleting the lights turns their panels dark.

## A. Unlit material for every graphic

The graphics' text already uses the engine's unlit `UnlitText` material. Their panels, bars and markers
use the Default Shape Material from Project Settings; with none set they fall back to the engine's **lit**
`BasicShapeMaterial` (the log says so for each graphic). Make an unlit one:

1. **Content Browser → Add → New Folder** under `Content`, name it `CC`. Open it.
2. **Add → Material**, name it exactly `M_CC_Unlit`. Double-click it.
3. Click the big result node. In **Details → Material**: **Material Domain** `Surface`, **Blend Mode** `Opaque`,
   **Shading Model** `Unlit`.
4. Right-click the graph → search **Vector Parameter** → add it. In its Details set **Parameter Name** to `Color`
   (exactly; the graphics set this parameter) and **Default Value** to white.
5. Drag from its top (RGB) output pin to **Emissive Color** on the result node.
6. **Save**, close the material editor.

`Config/DefaultGame.ini` already points the Default Shape Material at `/Game/CC/M_CC_Unlit`, so nothing to set in
Project Settings. To check: **Project Settings → Project → Common Court Graphics → Look → Default Shape Material**
shows `M_CC_Unlit`. Every graphic redraws with it on the next editor start (or when any setting there changes).

## B. Delete the default scene

In the **Outliner**, select each of these and press **Delete** (if one isn't there, skip it):

| Delete | Why |
|---|---|
| `SM_SkySphere` (or `BP_Sky_Sphere`) | sky backdrop |
| `SkyAtmosphere` | sky colour |
| `VolumetricCloud` | clouds |
| `ExponentialHeightFog` | fog in front of the graphics |
| `DirectionalLight` | sun; nothing unlit needs it |
| `SkyLight` | ambient light; same |
| `Floor` (a `StaticMeshActor`) | the template's floor |
| `PlayerStart` | not used; nothing is played |
| `CameraActor` | replaced by the Cine Camera below |

**Lighting to keep: none.** Text and shapes are unlit, so they render the same with no lights at all. With the sky,
atmosphere, clouds and fog gone, the background is solid black.

Keep the five graphics (`CCScoreBug_1`, `CCLowerThird_1`, `CCStatCard_1`, `CCShotChart_1`, `CCTicker_1`) and
`WorldSettings`/`WorldDataLayers` if listed (those can't be deleted anyway).

The editor may show a "lighting needs to be rebuilt" message; with no lights it doesn't matter, ignore it.

## C. Cine Camera at 16:9, framing the canvas

The graphics sit on the plane Y = 100, facing −Y; the web canvas's centre (960, 540) is world `X -464, Z -393`
(1 px = 1 unit). A 16:9 DSLR filmback (36 × 20.25 mm) at 50 mm shows exactly 1920 × 1080 units at a distance of
2666.67, so the canvas fills the frame and the canvas margins are the title-safe margins.

1. **Window → Place Actors**, search **Cine Camera Actor**, drag it into the level. Name it `ProgramCamera`
   (F2 in the Outliner).
2. **Details → Transform**: **Location** `X -464, Y -2566.67, Z -393`; **Rotation** `X 0, Y 0, Z 90`; Scale 1.
3. **Details → Current Camera Settings**:
   - **Filmback → Filmback Preset**: `16:9 DSLR` (Sensor Width 36, Sensor Height 20.25).
   - **Lens Settings**: leave. **Current Focal Length**: `50`.
   - **Focus Settings → Focus Method**: `Disable` (no depth of field).
   - **Constrain Aspect Ratio**: ticked.
4. **Details → Post Process** (on the camera, so it travels with it). Tick each box, then set:
   - **Lens → Exposure**: **Metering Mode** `Manual`, **Exposure Compensation** `0`,
     **Apply Physical Camera Exposure** unticked.
   - **Lens → Bloom**: **Intensity** `0`.
   - **Lens → Image Effects**: **Vignette Intensity** `0`.
   - **Film Grain**: **Film Grain Intensity** `0`.
   - **Color Grading → Misc**: **Tone Curve Amount** `0`, **Expand Gamut** `0` (palette colours come out as typed).
   - **Rendering Features → Motion Blur**: **Amount** `0`.
5. Look through it: right-click `ProgramCamera` in the Outliner → **Pilot 'ProgramCamera'**. Don't move the view
   while piloting (that moves the camera). Stop with the eject button at the top-left of the viewport.
6. Title safe overlay: while piloting, open the viewport options menu (top-left ☰) and tick **Safe Frames**.
   Unreal's title safe is 90% of the frame, which on 1920×1080 is exactly 96 px left/right and 54 px top/bottom.
   The graphics should touch, not cross, the inner rectangle: score bug and lower third at the left edge, the
   ticker at the left, right and bottom edges. If your build has no Safe Frames toggle, skip this: step 2's
   `test_slots.sh` checks title safe numerically.

Take everything on air to check the framing:

```bash
scripts/demo.sh
```

## D. Barlow Condensed as the graphics font

Barlow Condensed is by Jeremy Tribby, under the **SIL Open Font License 1.1**: free to use, embed and bundle;
it can't be sold on its own. The font files aren't added to this repo; only the Unreal font asset made from them,
in `Content/CC`, is.

1. Download it from Google Fonts (fonts.google.com/specimen/Barlow+Condensed → **Get font → Download all**).
   Unzip, and double-click `BarlowCondensed-SemiBold.ttf` → **Install** in Font Book. (The web app's labels use
   Barlow at weight 600, SemiBold; Condensed fits more on a line.)
2. Quit and reopen Unreal so it sees the new system font.
3. In `Content/CC`, double-click the font asset `BarlowCondensed-SemiBold_Font` (made when the `.ttf` was
   imported; importing makes a **Runtime** font, which Text Render components can't draw, so it is converted
   below). Starting fresh instead: **Add → User Interface → Font** with that same name.
4. In the font editor's **Details**:
   - **Font Cache Type**: `Offline`. (Text Render components can't draw Runtime fonts.)
   - **Import Options** (now visible):
     - **Font Name**: `BarlowCondensed-SemiBold`. On a Mac, Unreal looks the font up by its PostScript name
       (Font Book → the font → ⓘ shows it); a name it can't find silently builds the pages from another font.
     - **Height**: `64`.
     - **Use Distance Field Alpha**: ticked (sharp at any size).
     - **Distance Field Scale Factor**: `16` (default).
     - **Enable Antialiasing**: ticked.
     - **Include ASCII Range**: ticked.
     - **Chars**: empty. (If Chars has anything in it, the importer builds only those characters, even with
       Include ASCII Range ticked: no letters or digits.)
     - **Unicode Range**: `2013-2013,2019-2019,2026-2026` (`–`, `’`, `…`, on top of the ASCII/Latin-1 range,
       which has `·`; the lower third uses `·` and `–`, the others are spare).
     - **Texture Page Width / Max Height**: `1024` / `1024`.
5. **Save**, then build the font pages from those options: in the Content Browser, right-click
   `BarlowCondensed-SemiBold_Font` → **Reimport**. (Not the font editor's **Update** button: that only replaces a page
   with a TGA file. Switching Font Cache Type to Offline also builds pages, but from the Mac font panel's choice with
   default options: no distance field.) Reimport takes a few seconds with a distance field. Open the font again: the
   page under **Textures** should be 1024 wide, Compression **DistanceFieldFont (G8)**, sRGB off, and the preview
   should show Barlow Condensed (narrow letters, flat-sided round letters).
   **Use Distance Field Alpha must be ticked.** The text material (the engine's `UnlitText`) samples
   distance-field font pages; a page built without it can't be sampled and every string draws as a solid block.
   The log says so at startup (`Font … page … isn't a distance-field page`), and `scripts/test_textpixels.sh`
   fails on the pixels.
6. **Save** again.

Then `Config/DefaultGame.ini`'s Default Font points at it:
`DefaultFont=/Game/CC/BarlowCondensed-SemiBold_Font.BarlowCondensed-SemiBold_Font`. No graphic sets its own Font
(the level holds no font reference), so every one of them, through `ACCGraphicBase`, uses it. If the font is ever
Runtime again, every graphic's text is invisible and the log says
`Font BarlowCondensed-SemiBold_Font uses Font Cache Type = Runtime`. Restart the editor once to be sure every graphic redraws with it.

## E. Moving text stays sharp (no setup: project settings)

UE5's default anti-aliasing (TSR) blends each frame with earlier ones. On thin, bright text moving over a dark
plate (the ticker's crawl, rolling digits, cards swinging in) that history smears and doubles the letters, while
static graphics look sharp. `Config/DefaultEngine.ini` therefore sets, for the editor viewport and any output:

- `r.AntiAliasingMethod=1` (FXAA: works on each frame alone, no history),
- `r.MotionBlurQuality=0` (no motion blur, whatever a camera's post process says; `r.DefaultFeature.MotionBlur=False` was already set).

The crawl also places each letter on a whole canvas pixel. `scripts/test_motion.sh` checks it on what the operator
sees: it reads the editor's level viewport on consecutive frames (`UCCFrameCheck::StartMotionCapture`; if no
viewport pilots ProgramCamera, the first perspective viewport is set to, in game view), and compares the text edges
of the crawl, rolling digits, a card swinging in and a lower third's light sweep with the same text at rest.
Smeared text has wider edges, doubled text more of them. Under TSR the moving crawl had up to 1.31× the edges per
row of the crawl at rest; with FXAA it measures the same as at rest. Allowlist row:

| Class Path | Function Name |
|---|---|
| `/Script/CommonCourtBroadcast.CCFrameCheck` | `StartMotionCapture` |

## Save

**File → Save All** (the level, `M_CC_Unlit` and `BarlowCondensed-SemiBold_Font`).

## Check

After A–D, with the editor restarted:

- The Output Log at startup has **no** `no Shape Material … using the engine's lit BasicShapeMaterial` warnings and
  no `Runtime` font warning.
- Through `ProgramCamera`: black background; panels in the palette colours (score bug panel `#0E121A`, amber
  `#F2B705`); all text in Barlow Condensed.
- All five tests still pass (layouts measure their text, so the narrower font only changes widths).
- The pixels: `scripts/test_textpixels.sh` renders a frame through `ProgramCamera` with five graphics on air and
  checks that every string is drawn as letters (not a solid block, not missing), that no two letters of the
  ticker's crawl overlap, and that the frame holds exactly those five: nothing of an off-air graphic renders, no
  two graphics overlap, no lit pixels outside them, and no graphic draws plates with no text on them (an empty
  plate: a bar and a plate but no words, on air or caught mid-transition). It then proves the off-air check fails on a graphic caught
  mid-TakeOut. The frame is saved to `Saved/CCChecks/program.png`.
- **Minimum text size**: every string on air must be at least **18 px** tall at 1920×1080 (body text, labels,
  legends, DATA DELAYED), and credit and source lines (parts named `Credit…` / `Source…`) at least **15 px**, measured
  through the camera as drawn; a string below that, or too short to judge its letters, **fails** the check
  (`too small to read (12 px, minimum 15 px)`). One or two thin letters (`1`, `1B`) are judged on their ink alone.
  `scripts/test_textsize.sh` puts every graphic on air with real data from each Classic (and again with DATA DELAYED)
  and checks each frame.
- One checkpoint at any time: `scripts/check_frame.sh <name> <expected on air…>` (or `none`), the same whole-frame
  checks on whatever is up, frame saved to `Saved/CCChecks/<name>.png`. `scripts/demo.sh` runs one after each sport
  and stops on a failure. `CheckProgramText` takes two optional inputs, `ExpectOnAir` (comma-separated actor names
  or classes, or `none`) and `FrameName`; the allowlist row is unchanged.
  The motion capture sets the viewport it pilots to realtime: a viewport that isn't realtime keeps showing its last
  frame, a take-out half done (bar and plate, text already gone).
  Ticker letters half under the label block or the end cap are measured but not judged (`CC_CLIP` in
  `scripts/frame_report.py`). The timing tests (`test_ticker.sh`, `test_qbduel.sh`) need the editor in front, or
  Editor Preferences → General → Performance → **Use Less CPU when in Background** unticked.

`scripts/preflight.sh` (coming next) checks the material and font settings automatically.
