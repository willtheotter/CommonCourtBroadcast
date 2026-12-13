# Needs Will

Things I couldn't or shouldn't do unattended. Nothing here blocks the rest of the work.

1. **Content/Main.umap was saved at 20:49 (Dec 12) while Unreal quit,** after the rig commit (892b6d0): a "Save Content"
   prompt was answered with Save (not by me: I never answer it). I left the file as it is and did not commit it,
   since I can't tell what changed. If that save was yours and you want it kept, commit it; otherwise
   `git checkout -- Content/Main.umap` brings back the committed level (with the rig placed).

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
