# Early source Main10720/131CC poll

Engine: analysis/native/native-stream-start-r713

Canonical source remains editable C++17 in `full-src`. This stage connects
the existing normalized pad kernel to the source10720 call boundary after
140F0 clear preparation and before2A280, room10730, mode/HUD and geometry.
The already accepted renderer-owned SDK receive buffer supplies its input.
It does not create another device, global input owner or PS1 runtime.

Primary result: `source-main-pad-prefix-result.json`.
Verifier: `python -B record-main-pad-prefix.py`.
Retained Main: `source-main-pad-prefix-accepted.exe`.
Changed-source snapshot: `source-main-pad-prefix-code-checkpoint/full-src`.
The before snapshot and failed probes remain available. No deletions or
product/preview/story-gate changes.

## Behavior

`NativeMainPadPrefixCall` is a synchronous typed callback at the CPU prefix.
Its stack context is never retained by the world. The session owns the actual
decoded pad words as before. A historical receipt identifies ordinal, pool,
receive generation, context and before/after words. A later CPU/HUD refusal
retains the earned poll, including mapped12D74 reset fields for a disconnected
sample, and retries do not poll again or observe a different host arrival.

Actor13A64 consumes these decoded words. The old source-GPU poll after geometry
and its first-frame C6/root-camera guess are removed from that caller. Legacy
callers retain their existing behavior. Paused-menu held/direction/pressed
inputs are refreshed from the early decoded result, including stick direction.
Recording/playback remains explicitly unsupported by the prefix caller.

The first source-GPU frame uses the yaw actually stored by2408C. It does not
calculate what240D4 might later produce from a C6 actor. On subsequent frames
the existing completed-world/listener context is used. Previous-angle state
comes from the preceding poll, including paused/no-actor presentations.

An actual scene entry retains the input snapshot and listener lifetime but
has not executed an actor frame in the new world. The first implementation
incorrectly selected the completed-frame context merely because that retained
input snapshot was known; NewGame reached M001 then refused at `prefix_pc`.
The corrected branch uses the session's genuine first-entry state, the new
camera-reset receipt and the new pool membership. It does not alter frame PCs,
invent an actor epoch or relax the completed-world guard for later frames.

## Validation

Finite live test covers120actual early polls, digital press/release and analog
stick input. One refusal occurs after the early poll but before new black/HUD/
room publication; the retry retains that result. Both existing post-open and
post141C4 refusals remain covered without replaying actors, room, audio or GPU.
Actual captured raw/context/result rows are independently replayed through
original131CC, with explicit SDK device-status observations and normalized
Windows calibration. These rows qualify the supported ordinary poll path,
not recording/playback or arbitrary electrical transport states.

Actual Main runs exercise Options -> book -> M001, movement/speech, edited
audio settings, pad receive lifetime, early poll count and actor consumption.
Pause/menu/WM focus tests and default saved121 regression have separate logs.
The fixed40ms neutral trace is compared with the prior accepted caller; exact
scope and any differences are recorded in the primary result. Fresh audio
references use this stage's actual menu captures, through4A454 on44regions.

The prefix's source call order and zero131CC argument are also re-executed in
the existing whole10710 reference with explicit child seams. Complete10710
and whole Main are not inferred from those child seams or a field comparison.

## Next

Compose the inner pause-release loop27518..2754C with this same receiver. It
does131CC -> its own3/VSync0/0 window while holding Cross, inside one mode;
the current native wrapper still advances presentations. Complete13A20's
remaining caller state and bind the full10710/mode/post dispatcher afterward.
Mode4 has a distinct post24A0C, recording/file input and gameplay admission;
do not treat its resource diagnostic as a qualified ordinary mode3 caller.

Whole initial Main/common boot, default/all modes, full serial callback,
manual acoustic/pixel acceptance and the full campaign remain open.
Full port45%,9/20,whole_game_frame_completed=false. English only; no DeepSeek;
preserve the frozen r694 GTE object.
