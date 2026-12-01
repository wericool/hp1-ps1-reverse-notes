# Continue the native port

When asked «Продолжай делать порт» or "Continue the port",read STATUS.md,CONTINUE.md,RECOVERY.md and SNAPSHOT.json first. Inspect current files/git status;these documents do not authorize overwriting another person's uncommitted changes.

The active engine is r713 in engine/full-src. engine/sources.json is the production translation-unit list. Follow CONTINUE.md for the current campaign checkpoint and CONTINUE_PORT_RU.md for the full Russian handoff. The November mode-camera candidate is archived.

Goal:the complete playable native Windows game,not a viewer,an MVP,or a set of passing isolated functions. Reuse translated functions and existing PC menus/HUD. Preserve actual source control,data knownness,owner/lifetime and caller order. Never force flags,ready counters,process budget,actor epochs,or transitions to bypass a refusal.

Use native editable C++17. No PS1/MIPS emulator or static recompiler runtime in the shipped port. Finite original-code interpreters belong only to research tests. All game runs/tests are ENGLISH ONLY unless the user explicitly requests another language. Never use --all-languages. Paid DeepSeek calls are disabled.

No game assets,saves,disc images,raw full disassembly,compiled executables/object files,private keys,credentials or personal chat/memory data may be committed,including private mirror updates. Use an explicit allowlist and audit actual staged blobs with tools/audit.py --index before publishing. Obtain original inputs from the user;do not download copyrighted game data.

After meaningful work:update STATUS.md/CONTINUE.md and precise validation evidence. Separate kernel/source-reference proof,native integration,real window interaction and campaign acceptance. The long prior NewGame run is parent evidence under its old executable hash,not a fresh run of every later edit. Do not mark the whole game complete from green smoke tests. Keep this source tree independently restorable.
