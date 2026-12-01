# Continue the port

1. Build the current r713 engine using the [README](README.md). For the recorded M142 route, supply the English PAL extraction and a local copy of the M142/3 checkpoint identified in the [run record](docs/verification/m142-key88/run.json). Saves are local inputs.
2. Run `python -X utf8 tools/reverse/mirror_trace.py docs/verification/m142-key88`. The report shows the pickup at update 7477 and scene 31 as the first missing event. To repeat the input route, run PowerShell 7 from the repository root:

   ```powershell
   pwsh -File tests/routes/m142/replay.ps1 -Compiler g++ -CheckpointSave "C:/my-saves/source-postcloak-door3-m142-ready.sav" -OutputDirectory ./build/m142-attempt
   ```

   Use a new output directory for each run. The runner builds a separate diagnostic Main and checks the seed digest.
3. Carry the retained key from door 107 to door 89. The [ground path](docs/verification/m142-key88/candidate-ground-107-to-89.csv) was computed from collision geometry and still needs an input replay. Record the inventory change and the door transition.
4. Continue to the mirror. Look for scene 31, arrival at M117/8, bit 160, return to M142/8 and 120 updates of returned control in order. Record the first point where Main diverges. The script operands and event owners are in the [campaign notes](docs/CAMPAIGN.md).
5. Rebuild the decoded campaign index with `python tools/reverse/campaign.py --check`. Run the 68 Python regression tests with `python -B -m unittest discover -s tests -p "check_*.py"` after disc extraction. For original-executable comparisons use `python tools/run_semantic_checks.py --gam extracted/disc/EURO1.GAM` and `pwsh -File tests/Run-OriginalChecks.ps1`.

Other open work includes a second Continue after defeat and the original cold title startup. The patches under [cold-title](research/pending/cold-title/status.json) preserve that separate experiment.
