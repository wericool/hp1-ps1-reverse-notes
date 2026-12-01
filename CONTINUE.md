# Continue the port

1. Build the current r713 engine using the [README](README.md). For the recorded M142 route, supply the English PAL extraction and a local copy of the M142/3 checkpoint identified in the [run record](docs/verification/m142-cloak85-door89/run.json). Saves are local inputs.
2. Run `python -X utf8 tools/reverse/mirror_trace.py docs/verification/m142-cloak85-door89`. The report shows the door crossing at update 7915 and scene 31 as the first missing event. To repeat the input route, run PowerShell 7 from the repository root:

   ```powershell
   pwsh -File tests/routes/m142/replay.ps1 -Compiler g++ -RecordedRoute m142-cloak85-door89 -CheckpointSave "C:/my-saves/source-postcloak-door3-m142-ready.sav" -OutputDirectory ./build/m142-attempt
   ```

   Use a new output directory for each run. The runner builds a separate diagnostic Main and checks the seed digest.
3. For the current driver, omit `-RecordedRoute`. Start the next attempt with the local post-door-89 save. Pass its path as `-CheckpointSave` and its recorded digest `7859aef16fe755d02cf9b103bb37c41e7c1f080953593393abf55790044225dc` as `-CheckpointSha256`. Follow the input route after door 11 toward key 82 and test door 83. The latest attempt stopped at step 279 on the descent. Its target was (26624, 1033, 13568). At update 5221 Harry was still above the target with an empty inventory. At update 3855 he had reached the right height at (26323, 1033, 13161), about 506 units from the target. Check the landing against the 310-unit waypoint tolerance, then verify pickup and crossing. [Last sample and target](docs/verification/m142-key82-approach.json) Door 56 starts locked. For its use-handler trace, add `-TraceDoorUse`. [Door 56 evidence](docs/verification/m142-door56.json)
4. Continue to the mirror. Look for scene 31, arrival at M117/8, bit 160, return to M142/8 and 120 updates of returned control in order. Record the first point where Main diverges. The script operands and event owners are in the [campaign notes](docs/CAMPAIGN.md).
5. Rebuild the decoded campaign index with `python tools/reverse/campaign.py --check`. Run the Python regression tests with `python -B -m unittest discover -s tests -p "check_*.py"` after disc extraction. For original-executable comparisons use `python tools/run_semantic_checks.py --gam extracted/disc/EURO1.GAM` and `pwsh -File tests/Run-OriginalChecks.ps1`.

Other open work includes a second Continue after defeat and the original cold title startup. The patches under [cold-title](research/pending/cold-title/status.json) preserve that separate experiment.
