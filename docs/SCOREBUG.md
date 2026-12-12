# CC Score Bug (C++)

A broadcast score bug built entirely in code (`ACCScoreBug`) and driven over the
Remote Control API on `127.0.0.1:30010` with direct function calls (`/remote/object/call`).
It derives from `ACCGraphicBase`, which provides `SetDataDelayed`, `TakeIn` / `TakeOut` and the shared
look: see [GRAPHICS.md](GRAPHICS.md).

## Architecture

```
game data / operator           Remote Control API              ACCScoreBug (level Main)
(scripts, any local tool)  -->  127.0.0.1:30010 only       -->  UpdateScoreBug(6 values)
                                PUT /remote/object/call         SetDataDelayed(bool)   (base)
                                                                TakeIn() / TakeOut()   (base)
                                                                  |
                                                                  v
                                                    6 TextRender + 4 cube slabs, laid out in
                                                    OnConstruction from editable px values
```

- **Source:** `Source/CommonCourtBroadcast/CCScoreBug.h/.cpp`, on `CCGraphicBase.h/.cpp`
- **Actor in level:** `/Game/Main.Main:PersistentLevel.CCScoreBug_1` (verify: `scripts/rc_scorebug.sh describe`)
- **Layout:** 1 px = 1 Unreal unit at actor scale 1. The origin is the plate centre and the graphic faces +X.
  - The plate is 800×186, with an 8 px accent bar across the top and the clock block on the right 256 px.
  - Away row on top, home row below, divider between them.
  - Names are left-aligned 36 px from the plate edge; scores are right-aligned 28 px before the clock block.
  - The clock is centred in the upper half of the clock block, the status in the lower half.
  - Score bug values are under Details → ScoreBug → Layout / Colors / Data; font, materials, layering and transitions under Details → Graphic.
  - It keeps its own colours (white text, `#151B26` clock block, `#2C2C2C` divider), which differ slightly from the shared palette.
- **Data rules:**
  - `UpdateScoreBug` sets all six values at once and trims team names to `MaxNameLength` (10), logging a `LogCCScoreBug` warning when it trims.
  - `SetDataDelayed(true)` shows `DelayedText` ("DATA DELAYED") and holds every value on screen. Updates that arrive meanwhile are stored, not shown.
  - `SetDataDelayed(false)` shows the latest stored values, including the last real status.
- **Rendering:**
  - Text uses the engine's `UnlitText` material.
  - The slabs use `ShapeMaterial` (your unlit `M_CC_Unlit`, with a `Color` vector parameter wired to Emissive) through dynamic material instances.
  - Until that is assigned, the slabs fall back to the engine's lit `BasicShapeMaterial`, and the actor logs a warning.

## Remote Control

- **Localhost only:**
  - `Config/DefaultEngine.ini` binds engine HTTP servers to 127.0.0.1.
  - `Config/DefaultRemoteControl.ini` binds the web app (30000) and WebSocket (30020) to 127.0.0.1.
  - Per-user `Saved/Config/MacEditor/RemoteControl.ini` overrides both files, so keep Project Settings in step.
  - Check with: `lsof -nP -iTCP -sTCP:LISTEN | grep -E ':(30000|30010|30020)'`
- **Function allowlist:** `DefaultRemoteControl.ini` allows `/remote/object/call` only for `UpdateScoreBug`, `SetDataDelayed`, `TakeIn` and `TakeOut` on `CCScoreBug`, under Custom Allowed Remote Function Calls. [GRAPHICS.md](GRAPHICS.md#remote-control-allowlist) has the click steps.
  - Leave **Allow Any Remote Function Call** off: Allowed Origin is `*`, so any web page in a local browser could otherwise call any engine function.

```bash
scripts/rc_scorebug.sh describe
scripts/rc_scorebug.sh update HAWKS 42 COMETS 39 "4:32" 2ND
scripts/rc_scorebug.sh delayed on
scripts/rc_scorebug.sh delayed off
scripts/rc_scorebug.sh take out     # CLEAR: grows down into its bottom edge
scripts/rc_scorebug.sh take in      # TAKE: grows up from its bottom edge, 0.4 s
```

Raw request (what the script sends):

```bash
curl -sS -X PUT http://127.0.0.1:30010/remote/object/call -H "Content-Type: application/json" \
  --data '{"ObjectPath":"/Game/Main.Main:PersistentLevel.CCScoreBug_1","FunctionName":"UpdateScoreBug","Parameters":{"Home":"HAWKS","HomeScore":"42","Away":"COMETS","AwayScore":"39","Clock":"4:32","Status":"2ND"},"GenerateTransaction":false}'
```

A successful call returns `{}` with HTTP 200.

## Rebuild

Close Unreal first. While the editor is open, its Live Coding owns the module and a terminal build either refuses to run or leaves the editor on stale code.

```bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" CommonCourtBroadcastEditor Mac Development -project="$HOME/Documents/Unreal Projects/CommonCourtBroadcast/CommonCourtBroadcast.uproject" -waitmutex
```

- **Toolchain:** Xcode 26.6 is accepted by UE 5.9. `Engine/Config/Apple/Apple_SDK.json` allows Xcode 15.2.0 to 27.9.0, and Epic's tested version is 26.1.1.
- **Opening the project:** if you're asked "Rebuild modules?", answer Yes.

## Test

With Unreal open and level `Main` loaded:

```bash
scripts/test_scorebug.sh
```

It runs 5 states, 3 s apart (`DELAY=5` to slow down), then reads the values back over the API and checks the editor log. It ends with `PASS`, or `FAILED: n check(s)` and exit code 1.

### What you should see

| Step | Viewport | Output Log (`LogCCScoreBug`) |
|---|---|---|
| 1 | AWAY row: COMETS 0, HOME row: HAWKS 0, clock 12:00, status 1ST | none |
| 2 | Home name shows **THUNDERBIR** (10 chars), 18-15, 7:05, 1ST | Warning: `Home team name "THUNDERBIRD" is 11 characters; trimmed to "THUNDERBIR"` |
| 3 | Status shows **DATA DELAYED**; names, scores and clock stay at step 2 | `UpdateScoreBug received while data is delayed…` (plus `LogCCGraphics: CCScoreBug_1: SetDataDelayed(true)`) |
| 4 | HAWKS 30, COMETS 28, 0:00, HALF appear together | none (`LogCCGraphics: CCScoreBug_1: SetDataDelayed(false)`) |
| 5 | HAWKS 42, COMETS 39, 4:32, 2ND | none |

Also check:
- **Colours:** the plate is near-black blue, the accent bar yellow, the clock block slightly lighter than the plate, and the status text grey-blue next to white text.
- **Lighting:** colours don't change when you move the directional light. They can still shift with auto exposure (see Known limits).

## Known limits

- **Fonts must be Offline.** Text Render can't draw Runtime fonts (a plain imported TTF), so the text would be invisible; the actor logs a warning. `UnlitText` expects a distance-field font: tick Use Distance Field Alpha.
- **Exposure and tonemapping still apply.** Unlit stops lighting from changing the colours, but auto exposure and the tonemapper still shift them. For exact on-air colours, add a Post Process Volume (Unbound) with manual exposure, and check the tonemapper settings.
- **Text colour is approximate.** It goes to the material as a vertex colour and is converted from sRGB to linear (`bLinearizeTextColors`). If status text looks off next to the shapes, toggle that setting.
- **The object path is fixed to the actor's name.** Deleting and re-placing the actor, or using another level, changes the path: run `describe`, then update `OBJECT_PATH`. Play-In-Editor worlds have different paths (`UEDPIE_0_…`); these calls target the editor world.
- **Function buttons.** `TakeIn` and `TakeOut` have buttons. `UpdateScoreBug` and `SetDataDelayed` take parameters, so the Details panel shows no button for them (the editor only shows buttons for parameterless functions). Use **Apply Data From Details** instead.
- **No undo.** Remote Control calls are not recorded for undo (`GenerateTransaction: false`), and values sent at runtime aren't saved unless you save the level.
- **Name length counts characters, not width.** A 10-character name in wide letters can still reach the scores; lower `MaxNameLength` or `NameTextSize` if needed.
- **No authentication on the API.** It relies on localhost binding and the allowlist.
- **The editor may rewrite `CommonCourtBroadcast.uproject`.** It has changed the plugin platform lists before. Check `git status` after editor sessions and revert unwanted changes.
