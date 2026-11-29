# Current native engine and source evidence

Target:PS1 PAL HP1 data,editable native C++17,Windows D3D11/DirectWrite/XAudio2. Runtime units are listed in engine/sources.json. Read source profiles for exact original executable signatures and explicit platform seams.

Main composition is still incomplete. Recovered components include actual scene/arena/actor owners,ASL services,source graphics packets,original menu/HUD/text drawing,streaming/native audio,process budgets,early input and pause input joins. Per-component original checks do not prove whole Main or every campaign transition.

Relevant current source: native-pc-session.cpp,native_cold_scene.cpp,native-main-pad-prefix.h,native-sdk-pad-window.h,native-pause-release.h,native-mode-pad-edges.h,native-modal-primary-input.h,source_audio_spatial.cpp,recovered_gameplay.cpp. Existing SDK word contracts can be recovered while electrical serial/CD/GPU/SPU devices are replaced by the native Windows backends. Do not treat all SDK references as either wholly emulated or wholly absent.

Historical notes are in docs/history;they can contain superseded assumptions. In particular,address mentions are not recovered-function proof,131CC direction includes analog thresholds,13A20 is after53568/book and complements axis words,and27724 can call13A64 without an actor step. See CONTINUE.md for remaining joins.
