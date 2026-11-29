# Native inner pause-release continuation, r713, 2026-11-29

Engine: analysis/native/native-stream-start-r713

Canonical editable C++17 remains in full-src. Read PORT_STATUS.md first.
Primary result: source-pause-release-result.json; verifier:
`python -B record-pause-release.py`. This stage does not complete the game.

## Implementation and source boundary

native-pause-release.h translates27508..2754C, qualified against the actual
English GAM bytes. Initial27508 polls even when Cross has already been
released. A held result enters27518: poll,5B3E8(3),VSync(0),5B3E8(0),then
test the cached decoded held. The iteration polling released Cross still
waits and closes before returning27550. No runtime MIPS interpreter is added.

NativePcSession invokes this continuation inside the SAME mode/CPU ordinal.
Its borrowed renderer-owned NativeSdkPadWindow supplies the actual latest
receiver sample. Modal3/0 receipts are distinct from the outer Main window,
but use the same source mask, receive buffer and lifetime. Windows arrivals
replace electrical serial completion. These are not emulated hardware IRQs.

VSync yields until the actual registered presentation clock has observed a
later callback. No setter changes78AFC,process budget,source readiness or
actor epochs. Retry preserves completed poll/open/wait/close effects. The
public pending query includes an unfinished modal continuation without
entering finishPresentation. Geometry,room,Hud/menu,actors,audio,effects and
the Main tail do not run again during that wait. The soft-reset held counter
is accounted once per mode,including host retries.

Downstream primary13A64 consumes frozen_pad from the most recent earned
poll,which can be27508/27518. The original early10720 receipt remains a
historical receipt; it is not rewritten to pretend that no inner poll ran.
Legacy non-source-GPU wrappers are unchanged.

## Evidence

- check-pause-release-original:48cases,3026checks/0,4176actual original
  instructions; exact131CC/3/VSync0/0 order/arguments. The pad child and
  SDK/VSync are explicit reference seams. Includes no-held entry,extended
  holds,unrelated bits,and post-open/post-close retry ownership.
- check-pause-release-live:actual English title/save/load,M004 world,real
  renderer/input/audio owners;409checks/0,CPUordinal38,8polls,7iterations,
  7waits,7modal windows,2retained refusals,8same-mode invariant checks.
- Actual Main keyboard:Start opens pause,Continue selected,Space held and
  released. CPUordinal38,7polls,6inner waits;36menu checks/0. Acts on its own
  HWND only. No game-field or source-clock writes.
- Four fresh actual-Main audio fixtures35/50/60/120 replay original through
  4A454:1815checks/0,11813instructions,44regions per case.

Other final acceptance evidence,executable SHA256,177-object manifest and
precise default/fixed-time comparisons are recorded in the primary JSON.
The accepted executable and changed source checkpoint are sealed alongside
it. Run the verifier before using this result as current evidence.

Earlier failed fixture attempts are retained. The first omitted the loading
GPU boundary; diagnostic attempts hit a null room receipt in TEST code
before the first frame. Another omitted source-audio configuration. The
first hold route used a dialogue-gated save and never opened pause; it is
not a pass. The successful fixture uses the existing M004 lesson save and
observes the actual Continue selection. These failures are not acceptance.

## Continue the full port

Inspect original13A20..13A60 and its actual27028 callers next. Catalog search
`pause-release-next-13A20-catalog-20261129.log` found a source-oracle range,
not an already translated whole13A20. Existing13A64 and131CC must be reused.
Do not confuse a range endpoint labeled suite-verified by the heuristic
catalog with a recovered function body. Compose remaining caller state,
then full10710/mode/post dispatch and the initial common Main prefix.
Original disassembly is saved in pause-release-next-13A20-original-20261129.txt:
it reads raw78D90 and previous78E2C,stores pressed78E38/released78E34 and
previous78E2C,and complements78DF4/78DF0. Preserve their actual initial
knownness and distinguish raw buttons from analog-merged decoded held.
The existing menu edge calculation is not proof of this whole function.

Mode4 shares update27028 but has post24A0C,not24790. Its resource diagnostic
does not prove gameplay admission. Recording/playback,full serial callback,
other modes/default Main composition,manual pixel/acoustic acceptance and
full campaign remain open. Full port45%,9/20,whole_game_frame_completed=false.
English only;no DeepSeek;no cleanup/deletion;preserve frozen r694 GTE object.
