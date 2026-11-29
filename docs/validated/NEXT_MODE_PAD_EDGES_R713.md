# Mode13A20 pad finalization, r713, 2026-11-29

Engine: analysis/native/native-stream-start-r713

Read PORT_STATUS.md first. Canonical editable C++17 stays in full-src.
Primary:source-mode-pad-edges-result.json; verifier:`python -B record-mode-pad-edges.py`.
Whole game/whole Main are still incomplete.

## Recovered source

native-mode-pad-edges.h translates the complete13A20..13A60 and qualifies
the actual27630 callsite. The three auxiliary_reset_words in the existing
NativePrimaryInputState already own1834/1840/183C; use them rather than a
second edge state. Actual scene12D74 and ordinary Main13128 initialize them.
Unknown initialization refuses; it never becomes a synthetic zero.

13A20 uses1798(78D90),previous1834(78E2C),and emits pressed1840(78E38),
released183C(78E34),then previous1834.1798 is NativePadWords.direction,
INCLUDING analog threshold directions. It is neither active-low Windows raw
buttons nor1818's actor-relative held. This corrects the shorthand "raw78D90"
in the previous handoff:131CC has already merged analog directions into it.

The final two instructions complement the32-bit axis words17FC/17F8. NOR is
bitwise complement,not arithmetic negation:zero becomes-1. Preserve exact
bit patterns.131CC overwrites those axes on the next earned poll.

NativePcSession calls finalize_mode_pad after its earned53568/window and
2760C/book boundary,before paused/no-actor/actor continuation. The save route
also reaches it before its early presentation return. The single receipt
guards scene/CPU ordinal and the committed auxiliary/axis words on retry.
Actor13A64 receives the finalized axes. Historical10720 poll receipts remain
unchanged. Legacy non-source-GPU entry paths are unchanged.

## Evidence

2048whole-original cases:22530checks/0,34816instructions;all five store
values,addresses,PCs/order and unchanged poll fields. Includes arbitrary
32-bit directions/axes,zero/high-bit cases,and unknown auxiliary refusal.

Actual title/save/load source world120mode frames:1628checks/0,120captured
whole-original13A20 replays,one analog case,one post13A20 refusal/retry and
the two prior SDK/GPU late refusals. Earned axes cannot be complemented a
second time. The actual actor input snapshot observes finalized axes.

Final-Main keyboard pause/Continue/Cross hold/release,focus pause/resume,
Options/book/NewGame/M001 and default saved121 are recorded in the primary
JSON,along with fixed-clock comparisons and fresh original audio fixtures.
Use that JSON for the executable SHA256 and current validation limits.

## Next:actual13A64 callers,not another implementation of13A20

Inspection discovered the still-open join at27724:control!=0 calls13A64
WITHOUT an actor step,then240D4. The current native paused wrapper skips the
actor phase and still projects menu edges from current held. That does NOT
prove the original paused input cadence. Recover this call path next and
feed existing2B698 from real owned primary words,including their timing.
Do not simply delay every menu field or substitute auxiliary13A20 edges for
primary78E08:the original menu reads primary78E08 and explicitly changes
auxiliary78E38 on Continue/Quit.

NativePrimaryInputState currently ties visited/last_ordinal to actor quanta.
A real paused13A64 must update source words while actor time stays still.
Do not manufacture process.step_open/loop_open or advance actor epochs to
satisfy its existing admission API. Separate source input calls from host
actor metadata with actual caller provenance. Preserve secondary batch
behavior:control!=0 branches before27658's batch-index clear. Also compose
275AC..275C8 resume-held/primary-clear stores and menu12D74 effects on the
same input owner;do not keep private incompatible copies of global pad words.

Original containing spans are retained in
mode-pad-edges-next-primary-callers-20261129.txt. Then finish27028 input and
camera joins,full10710/mode/post dispatch,initial common Main/default/other
modes and campaign. Mode4 post is24A0C,not24790;its diagnostic is not gameplay.

Whole27028/10710/Main,recording/playback,full hardware serial callback and
manual acoustic/pixel acceptance remain open. Full port45%,9/20,no new story
gate,whole_game_frame_completed=false. English only;DeepSeek off;no cleanup;
never rebuild the frozen r694 GTE object.
