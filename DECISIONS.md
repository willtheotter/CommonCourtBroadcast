# Decisions (unattended run)

One line each: the decision, then why.

- Motion check reads the editor's level viewport (FViewport::ReadPixels) on consecutive frames, not the scene capture: the capture path already turns temporal AA off, so it can't see the smear the operator sees.
- If no level viewport is piloting ProgramCamera, the motion check sets the first perspective viewport to pilot it: that is the program view, and it changes only editor view state, not the level.
- StartMotionCapture allowlist row added to Config/DefaultRemoteControl.ini (the per-user Saved RemoteControl.ini holds no allowlist entries, so the project file's rows load on restart).
- Anti-aliasing for the program: FXAA (r.AntiAliasingMethod=1), not none: no history so nothing smears, and text edges stay smooth (no AA would make thin letters jagged).
- Motion blur off with r.MotionBlurQuality=0 in project settings rather than on ProgramCamera's post process: it holds for every camera and needs no level edit.
- Crawl letters snapped to whole canvas pixels (1 canvas px = 1 output px at 1080p).
- The editor viewport piloting ProgramCamera is put in game view (no grid): the measured TSR baseline showed the editor grid behind the program.
- Motion check limits: moving text may have edges at most 15% + 0.6 px wider than at rest, and (crawl) at most 1.15x the edges per row (1.2x for cards and lower thirds); under TSR the crawl reached 1.31x, with FXAA 1.03x. Rolling digits skip the edge count (two digits overlap by design mid-roll).
- Camera rig: frame checks wait (up to 15 s) for the camera to be back on the program frame, so a checkpoint never judges a moved frame.
- Shot chart: kept the 22° tilt and aimed the court at the camera (scale and shift about the half-court edge so it projects where the flat edge would); lowering the tilt alone still spilled at 8° and looked flat.
- Spray chart: labels pick the first of eight spots round the marker that covers no marker or label, so the label stays next to its own ball.
- Force-quit (kill -9) an Unreal instance I had started that was stuck on a "Save Content" prompt at quit: the only unsaved changes were my tests' (property writes), the restore list was empty, and discarding them writes nothing. A save made at 20:49 by someone at the editor is left on disk, uncommitted (see NEEDS_WILL.md).
- Tests write properties over Remote Control with GenerateTransaction=false, so the level isn't marked changed and quitting doesn't prompt.
- Crawl: the whole run moves in whole pixels and each letter keeps its exact place within it (rounding each letter separately made small credit text unevenly spaced).
