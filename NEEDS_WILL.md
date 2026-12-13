# Needs Will

Things I couldn't or shouldn't do unattended. Nothing here blocks the rest of the work.

1. ~~Content/Main.umap save~~ **Resolved 2026-12-13:** the 20:49 save was Will placing CC Camera Rig, and the 21:59 save was Will's too; committed as is.

2. **One clean end-to-end run of `scripts/demo.sh`.** The first full run passed all six segments through Ohtani
   (every ground truth, camera cue and checkpoint), then the editor was quit from outside the run at 21:59. It
   was an orderly exit, not a crash, and nothing in the scripts quits it. That run stopped at the CLEAR after
   Ohtani. Two reruns after reopening it ran in the background, slow, and the court orbit missed its 15 s
   window: Chrome or Claude kept coming to the front, and the machine showed someone active (0 s idle). I
   stopped there rather than keep taking the screen. Each sport video passed in full (`demo_basketball`,
   `demo_football`, `demo_baseball`, `demo_racing`), and so did Daytona. With the editor in front:

   ```bash
   COUNTDOWN=0 scripts/demo.sh
   ```

3. **Recording the videos** (not done unattended: see REPORT.md for one command per video). Screen capture
   needs macOS Screen Recording permission for the terminal that runs ffmpeg.
