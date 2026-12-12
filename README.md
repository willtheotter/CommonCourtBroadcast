# CommonCourtBroadcast

Broadcast graphics built as C++ actors in Unreal Engine 5.9 and driven by the Remote Control API.
Each graphic is created entirely in code, and a single HTTP call updates all its values at once.

- [docs/GRAPHICS.md](docs/GRAPHICS.md): the shared base (`ACCGraphicBase`): palette and font in one place, DATA DELAYED, TakeIn/TakeOut transitions, and the allowlist.
- [docs/SCOREBUG.md](docs/SCOREBUG.md): the score bug.
- [docs/LOWERTHIRD.md](docs/LOWERTHIRD.md): the lower third (headline, subtitle, tag, accent; sizes to its text; staged take in/out).
- [docs/STATCARD.md](docs/STATCARD.md): the team / player stat card (3–5 rows, change underlines, rows staggered in).
- [docs/SHOTCHART.md](docs/SHOTCHART.md): the shot chart: Kobe's 81 on a 3D half court, with a replay script.
- [docs/TICKER.md](docs/TICKER.md): the score ticker (a crawl that keeps its place on updates, clean edges).

## Architecture

```
score data (script / local tool)
   └─ PUT http://127.0.0.1:30010/remote/object/call
        └─ ACCScoreBug in level Main
             ├─ UpdateScoreBug(Home, HomeScore, Away, AwayScore, Clock, Status)
             ├─ SetDataDelayed(bool)  → shows "DATA DELAYED", holds values   (ACCGraphicBase)
             └─ TakeIn() / TakeOut()  → animated on / off air                  (ACCGraphicBase)
```

- `Source/CommonCourtBroadcast/CCGraphicBase.*` is the shared base and `CCGraphicsSettings.*` the palette (Project Settings → Common Court Graphics).
- `Source/CommonCourtBroadcast/CCScoreBug.*` is the score bug. Its layout is recalculated in `OnConstruction` from editable pixel values (800×186 plate), and the shapes and text are unlit.
- `Source/CommonCourtBroadcast/CCLowerThird.*` is the lower third (1100×140 box; the plate sizes to its text).
- `Source/CommonCourtBroadcast/CCStatCard.*` is the stat card (640×500 box).
- `Source/CommonCourtBroadcast/CCShotChart.*` is the shot chart (600×740 box, court in 3D).
- `Source/CommonCourtBroadcast/CCTicker.*` is the ticker (1728×56 box).
- `scripts/rc_scorebug.sh` provides the `describe`, `update`, `delayed on|off` and `take in|out` commands.
- `scripts/test_scorebug.sh` is the score bug's end-to-end test.
- `scripts/rc_lowerthird.sh` / `test_lowerthird.sh` and `scripts/rc_statcard.sh` / `test_statcard.sh` do the same for the lower third and the stat card, on the shared helpers in `scripts/rc_lib.sh`.
- `scripts/rc_ticker.sh` and `scripts/test_ticker.sh` drive and test the ticker.
- `scripts/test_shotchart.sh` tests the shot chart, and `scripts/replay_shotchart.py` replays Kobe's 81 into it at 1x, 5x or 20x. Both read the timeline from the common-court web app in place; it isn't copied into this repo.
- `Config/DefaultRemoteControl.ini` and `Config/DefaultEngine.ini` hold the security settings below.

## Requirements

- macOS on Apple Silicon.
- Unreal Engine 5.9, installed by the launcher at `/Users/Shared/Epic Games/UE_5.9`.
- Xcode 26.x. Xcode 26.6 is tested; the engine accepts Xcode 15.2 to 27.9, per `Engine/Config/Apple/Apple_SDK.json`.
- Python 3, used by the scripts to build JSON.

## Build

Close Unreal, then:

```bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" CommonCourtBroadcastEditor Mac Development -project="$PWD/CommonCourtBroadcast.uproject" -waitmutex
```

Then open `CommonCourtBroadcast.uproject`. If Unreal asks "Rebuild modules?", answer Yes.

In the level, the actor needs an Offline font with the distance-field option and an unlit material with a `Color` parameter. [docs/SCOREBUG.md](docs/SCOREBUG.md) explains both.

## Test

With Unreal open and level `Main` loaded:

```bash
scripts/test_scorebug.sh
```

The test runs five game states 3 seconds apart:
1. Tip-off, 0-0.
2. An 11-character team name, which should be trimmed to 10 with a warning in the log.
3. DATA DELAYED, with an update sent during the hold.
4. The hold released, so the held values appear.
5. Final score.

It then reads the values back over the API, checks the editor log and prints `PASS` or `FAILED`. The viewport and log checklist is in [docs/SCOREBUG.md](docs/SCOREBUG.md#test).

## Security choices

- **Localhost only.** The Remote Control HTTP API (30010), WebSocket (30020) and web app (30000) are bound to `127.0.0.1`. Check with `lsof -nP -iTCP -sTCP:LISTEN | grep -E ':(30000|30010|30020)'`.
- **Function allowlist.** `/remote/object/call` is allowed only for the functions listed in [docs/GRAPHICS.md](docs/GRAPHICS.md#remote-control-allowlist), per class, through Custom Allowed Remote Function Calls.
- **Allow Any Remote Function Call stays off.** The API's allowed origin is `*`, so with it on, any web page in a local browser could call any engine function.
- **Refused-call test.** Calling a function that isn't allowed, such as `ApplyDataFromDetails`, returns HTTP 400 ("unavailable remotely").
- **No credentials** are stored in the repo or the scripts. Unreal's own per-user settings under `Saved/` are git-ignored.

## Known limits

- **Offline fonts only.** Text Render components can't draw Runtime fonts, so a plain imported TTF shows nothing.
- **Exposure can shift colours.** Unlit stops lighting from changing them, but auto exposure and tonemapping still apply. Use manual exposure for exact on-air colours.
- **The object path is tied to the actor.** `/Game/Main.Main:PersistentLevel.CCScoreBug_1` changes if the actor is re-placed; run `scripts/rc_scorebug.sh describe` to check it. Calls target the editor world, not Play-In-Editor.
- **No undo, and calls aren't saved.** Remote calls aren't recorded for undo, and values sent at runtime aren't saved unless the level is saved.
- **Name length is measured in characters.** It doesn't account for how wide the letters are.
- **The API has no authentication.** It relies on the localhost binding and the allowlist.
