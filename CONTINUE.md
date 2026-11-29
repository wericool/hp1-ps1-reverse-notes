# Start here:continue the port

1. Inspect git status and read SNAPSHOT.json/STATUS.md. Verify the untouched checkout using `python tools/verify_snapshot.py`.
2. Build with `python tools/build.py --compiler PATH_TO_GXX`. Use your own PAL executable/data;RECOVERY.md explains extraction. If absent,ask the user to supply their own inputs. Do not fabricate asset success.
3. Run `python tools/run_semantic_checks.py --compiler PATH_TO_GXX --gam extracted/disc/EURO1.GAM`. These tests need no saves and only run the English build's original source.
4. First unfinished task:the actual2772C/240D4 camera/listener return for paused/save modes. Read `work-in-progress/mode-camera/README.md` and its manifest. The existing update_source_audio_listener already implements240D4. Do not recover the same function again. The accepted ordinary finish_frame_listener also handles post-actor/play-time effects;calling that wrapper during pause would be wrong.
5. The candidate extracts a shared C6 pose reader and records a separate scene/CPU-ordinal camera return. Preserve actor metadata and unknown/null-camera state. Before adopting it,strengthen the shared78A28 read using its actual knownness API,run finite original positive/null camera cases,and test host retries/real pause/save. Do not force actor PCs to27748 to satisfy admission. The no-actor control0 path still needs369F0/4D210 predecessor composition before its camera return can be claimed.
6. After that:ordinary early-poll/global-pad to53568 binding;actual auxiliary78E38 cadence for save318B8;full27028/mode/post/10710 and initial Main/default/other modes;then remaining campaign gates. Mode4 has post24A0C,not24790. A resource diagnostic is not gameplay admission.

Optional WIP application:`python tools/apply_camera_wip.py`. It checks every base file digest and keeps local preimages under build/. Do this only on the correct unchanged baseline;otherwise inspect the diff manually.

Saves and live GPU/audio memory captures are deliberately absent. Reconstruct them through genuine game interactions and the documented producers using your own data,or request the user's local checkpoint. The original local suite's golden data and old frozen reference objects are not required to compile the port and are not secretly embedded here. Do not claim those historical fixtures were restored or rerun automatically.
