# Continue the port

See [the Russian development handoff](CONTINUE_PORT_RU.md) for the full sequence and local project layout.

1. Build r713 and extract your English PAL disc using the [README](README.md). The latest local player checkpoint is `source-m144-troll-chase-ready.sav`. It loads M144 entrance 5 with story flag 160 set and scalar 40 at 1. Check its digest in the [run record](docs/verification/m144-troll-start/run.json).
2. From the first available updates, steer Harry through the chase. Verify actor 64 writing 2 to scalar 40 and requesting M184, observe actual arrival, then load the resulting checkpoint in a fresh production process. To replay the preceding intro from your own post-mirror checkpoint, run

   ```powershell
   pwsh -File tests/routes/m142/replay.ps1 -TrollChase -CheckpointSave "C:/my-saves/source-m142-postmirror-ready.sav" -OutputDirectory ./build/troll-intro
   ```

   To verify the captured intro without original game resources, run `python -X utf8 tools/reverse/troll_trace.py docs/verification/m144-troll-start`.
3. To inspect the door and book crossings without a disc, run `python -X utf8 tools/reverse/mirror_trace.py docs/verification/m142-mirror-dispatch`. The CSV and its companion VM trace record the five stages in one run.
4. To reproduce that input run, supply the local key-80 checkpoint. From the repository root run

   ```powershell
   pwsh -File tests/routes/m142/replay.ps1 -Compiler g++ -TraceMirrorScene -CheckpointSave "C:/my-saves/source-m142-key80-ready.sav" -CheckpointSha256 73339b55bcbfed020bdfcd77592d7f5e9106ceb6a35a8000d6b9242bea18cd20 -OutputDirectory ./build/mirror-replay
   ```

   Use a new output directory. The trace records the original cutscene handler and progress writes. The earlier capture with the cloak and door checkpoints can also be replayed with `-RecordedRoute m142-mirror-return`.
5. Rebuild the decoded campaign index with `python tools/reverse/campaign.py --check`. Run the Python regression tests with `python -B -m unittest discover -s tests -p "check_*.py"` after disc extraction. For original-executable comparisons use `python tools/run_semantic_checks.py --gam extracted/disc/EURO1.GAM` and `pwsh -File tests/Run-OriginalChecks.ps1`.

Other open work includes a second Continue after defeat and the original cold title startup. The patches under [cold-title](research/pending/cold-title/status.json) preserve that separate experiment.
