# Progress (unattended run, started 2026-12-12)

Resume from the first unchecked item. Each item is committed separately; see DECISIONS.md for choices made.

- [x] 1. Moving-text smear fixed; viewport motion check (scripts/check_motion.sh)
- [x] 2. Camera rig: test_camera.sh passing, committed (with Content/Main.umap: rig placed); shot chart aimed at camera, spray letters clear (piece 3 done); pushed cc86287
- [x] 3. ON THIS DAY news for seven dates
- [x] 4. Classic: Super Bowl LI (Brady): build/verify/sb51/replay_sb51 scripts, docs/SUPER_BOWL_51.md; dry runs and live --jump PASS
- [x] 5. Classic: Ohtani, 2025 NLCS Game 4: Retrosheet 2025 post-season (released); build/verify/nlcs_g4/replay_nlcs_g4, docs/NLCS_G4.md; dry runs PASS, live --highlights PASS
- [x] 6. scripts/clear_all.sh (tested with a lower third on, DATA DELAYED on, camera mid-push) and scripts/rundown.sh with C = CLEAR (live C 7 C PASS), docs/RUNDOWN.md
- [x] 7. Videos: scripts/demo_lib.sh segments + demo_basketball/football/baseball/racing.sh and demo.sh; --camera push-ins in six replays (scripts/camera_cue.py); each sport video run live, PASS; docs/DEMO.md
- [ ] 8. Final test pass; recordings if possible
- [ ] 9. README, CHEATSHEET.md, REPORT.md, push

## Now

Item 8: final test with Unreal in front: every test_*.sh, dry runs, verify_* truth checks, test_motion, then the five videos live (demo.sh last); then try frame rendering to ~/Desktop/broadcast-videos/.
