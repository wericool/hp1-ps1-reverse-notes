# Native Windows port · 1 December 2026

The editable r713 engine contains 178 translation units and 825 C++ source and header files in their build dependency closure. The production tree now includes the mode-camera return, save/load UI and game-over paths. November's standalone camera patch predates this tree.

**Campaign checkpoint.** From the genuine M142 entrance 3 save, native Main passed doors 79, 9 and 107. Harry jumped at update 7447, acquired key 88 at 7477 and landed on the upper shelf at 7479. After the return to the start at 7643, his inventory retained the key through the last sample at 9081. The input driver used ordinary controls. The 760-second run ended before door 89. The replay seed is the checkpoint before collecting the key. [Input hashes and run details](docs/verification/m142-key88/run.json)

The mirror actor compared its zone with Harry's 9,091 times. Its zone was 5 and Harry visited zones 2, 4, 8, 11 and 12. Scene 31 is the first unobserved event. The following book transition, bit 160 and return of control await a gameplay run. [Trace and route analysis](docs/CAMPAIGN.md)

**Production checks in the source workspace.** New Game reached M001 control at update 4316. Loading M142 ran for 121 updates. The M004 book wrote a save through keyboard input and reloaded it in a fresh process. A clean rebuild matched all 178 original object files. A second Continue after defeat, the cold title path and a continuous campaign to the credits remain open. [Gameplay checks](docs/verification/acceptance.json) · [Build comparison](docs/verification/build.json)

**Research coverage.** The European decoder covers 441 ASL commands. The scan indexed 59 WADs, 312 distinct map-request sites, 117 parent door scripts and 103 candidate transitions. Two maps have partially explored script paths. Static transitions alone cannot establish gameplay completion. [Campaign index](research/campaign/transitions.json)

The GitHub checkout was also built and launched using regenerated menu images. The 68 Python tests and six original-code comparisons passed. A separate 25-second M142 load and input replay reached update 207. [Checkout verification](docs/verification/github-checkout.json)
