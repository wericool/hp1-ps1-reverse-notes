# Native Windows port · 1 December 2026

The editable r713 engine contains 178 translation units and 825 C++ source and header files in their build dependency closure. The production tree now includes the mode-camera return, save/load UI and game-over paths. November's standalone camera patch predates this tree.

**Current campaign checkpoint — M144/5.** Doorway 139 requested M144 at update 370, entrance 5 loaded at 371, and the original intro actor wrote 1 to scalar 40 at 1009. Camera, chase and hub scripts left their waits. Two runs reached update 1129. Separate production processes loaded the entry and chase slots for 121 and 180 updates respectively. The next target is actor 64 writing 2 and requesting M184 during normal play. [Troll chase evidence](docs/verification/m144-troll-start/run.json) · [Continuation guide](CONTINUE_PORT_RU.md)

The public checkout passed 87 regression tests, reproduced the 59-map index, replayed the intro through update 1131 and independently loaded the chase slot for 180 updates. [Checkout verification](docs/verification/github-checkout.json)

**Earlier mirror checkpoint.** From the key-80 save, Harry refreshed cloak 16 at update 3839, spent the key at door 81 at 3993 and arrived at waypoint 115 at 4045. The mirror book opened at M117/8 at update 5054 with flag 160 set. Harry returned to M142/8 at 6785 and regained control for 120 updates by 7229. A second input replay repeated both transitions. A single instrumented run then verified all five events, including the original actor creating cutscene 31 and the write of flag 160 after book activation. [Complete event trace](docs/verification/m142-mirror-dispatch) Separate production processes loaded the post-door and post-book saves for 121 updates each. [Mirror and reloads](docs/verification/m142-mirror-return/run.json)

The route to this checkpoint includes keys 88, 82 and 80 and doors 89 and 83. The route and its tests now check the destination against the placed PAL waypoint. Door 83 leads to waypoint 116. [Key 82](docs/verification/m142-key82/run.json) · [Door 83 and key 80](docs/verification/m142-door83/run.json) · [Door 89](docs/verification/m142-cloak85-door89/run.json)

**Production checks in the source workspace.** New Game reached M001 control at update 4316. Loading M142 ran for 121 updates. The M004 book wrote a save through keyboard input and reloaded it in a fresh process. A clean rebuild matched all 178 original object files. A second Continue after defeat, the cold title path and a continuous campaign to the credits remain open. [Gameplay checks](docs/verification/acceptance.json) · [Build comparison](docs/verification/build.json)

**Research coverage.** The European decoder covers 441 ASL commands. The scan indexed 59 WADs, 312 distinct map-request sites, 117 parent door scripts and 103 candidate transitions. Two maps have partially explored script paths. Static transitions alone cannot establish gameplay completion. [Campaign index](research/campaign/transitions.json)

For the mirror update, 80 tests passed, the 59-map index reproduced, and both exports matched all 825 production files. The public checkout loaded the post-mirror checkpoint for 121 updates. Its diagnostic input driver also ran for a 60-second smoke test. [Checkout verification](docs/verification/github-checkout.json)

For the earlier door 89 update, the public checkout compiled all 178 production units, passed 72 Python tests and reproduced the campaign index from 59 WADs. Its executable loaded the post-door checkpoint for 121 updates. The key was spent and the door-open flag was set. Earlier checkout checks also cover the menu images, player launch and six original-code comparisons. [Checkout verification](docs/verification/github-checkout.json)
