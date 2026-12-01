# Continue the port

1. Build r713 and extract your English PAL disc using the [README](README.md). The latest local player checkpoint is `source-m142-postmirror-ready.sav`. It resumes at M142 entrance 8 with story flag 160 set. Check the digest in the [run record](docs/verification/m142-mirror-return/run.json).
2. Follow the exit to M144/5 and observe the original write of 1 to scalar 40 at the start of the chase. Save the first independent reload after the transition. [Campaign conditions](docs/CAMPAIGN.md)
3. To inspect the door and book crossings without a disc, run `python -X utf8 tools/reverse/mirror_trace.py docs/verification/m142-mirror-dispatch`. The CSV and its companion VM trace record the five stages in one run.
4. To reproduce that input run, supply the local key-80 checkpoint. From the repository root run

   ```powershell
   pwsh -File tests/routes/m142/replay.ps1 -Compiler g++ -TraceMirrorScene -CheckpointSave "C:/my-saves/source-m142-key80-ready.sav" -CheckpointSha256 73339b55bcbfed020bdfcd77592d7f5e9106ceb6a35a8000d6b9242bea18cd20 -OutputDirectory ./build/mirror-replay
   ```

   Use a new output directory. The trace records the original cutscene handler and progress writes. The earlier capture with the cloak and door checkpoints can also be replayed with `-RecordedRoute m142-mirror-return`.
5. Rebuild the decoded campaign index with `python tools/reverse/campaign.py --check`. Run the Python regression tests with `python -B -m unittest discover -s tests -p "check_*.py"` after disc extraction. For original-executable comparisons use `python tools/run_semantic_checks.py --gam extracted/disc/EURO1.GAM` and `pwsh -File tests/Run-OriginalChecks.ps1`.

Other open work includes a second Continue after defeat and the original cold title startup. The patches under [cold-title](research/pending/cold-title/status.json) preserve that separate experiment.
