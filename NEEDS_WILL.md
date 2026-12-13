# Needs Will

Things I couldn't or shouldn't do unattended. Nothing here blocks the rest of the work.

1. **Content/Main.umap was saved at 20:49 (Dec 12) while Unreal quit,** after the rig commit (892b6d0): a "Save Content"
   prompt was answered with Save (not by me: I never answer it). I left the file as it is and did not commit it,
   since I can't tell what changed. If that save was yours and you want it kept, commit it; otherwise
   `git checkout -- Content/Main.umap` brings back the committed level (with the rig placed).
