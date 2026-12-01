# Recover on another computer

The public and private mirrors both contain a complete current **runtime source** closure. There is no required original drive letter or private repository. This snapshot contains178runtime C++ units and their headers.

## Required

- Windows x64 with D3D11,DirectWrite,XAudio2.9 support.
- Python3.10+;the checked local interpreter was3.13.15.
- MinGW-w64/WinLibs x64 GCC16.2.0 UCRT POSIX SEH was the source workspace's toolchain. Pass its path using --compiler;it is not vendored.
- To RUN:test with your own PAL EnFrDe release,English selected. Input identity is recorded in docs/required-inputs.json;source profiles deliberately refuse different source versions. The extraction tool opens your CUE/BIN read-only and refuses silently replacing changed extracted files.

```powershell
python tools/verify_snapshot.py
python tools/audit.py
python tools/build.py --compiler C:/toolchains/mingw64/bin/g++.exe
python tools/hp1_assets/extract_hp1.py --cue C:/my-disc/HP1.cue
python tools/hp1_assets/prepare_menu.py
python tools/run_semantic_checks.py --compiler C:/toolchains/mingw64/bin/g++.exe --gam extracted/disc/EURO1.GAM
./build/native-pc-main.exe . --profile ./local-data/player
```

The optional CMake target is `cmake -S engine -B build-cmake -G Ninja -DCMAKE_CXX_COMPILER=PATH_TO_GXX`,then `cmake --build build-cmake`. The Python build reproduces the source project's MinGW flags and Windows link libraries directly;it is the primary recovery command.

For the campaign route and its input hash, see [CONTINUE.md](CONTINUE.md). A fresh build may have a different PE timestamp and checksum. The current source workspace build and the diagnostic run have separate executable identities.

User preferences,saves,extracted assets,compiled binaries,raw disassembly and personal assistant memories are intentionally not backed up. Knowledge of recovered behaviour,source,hashes,scope and next work is backed up. Metrics/codepoint metadata in text_glyph_data.inc are interface metadata only;the actual FINU glyph images remain in your own game data.

The local evidence summaries retain previous results but omit fixture bytes and machine-specific logs. All baseline runs were English-only. Fresh-clone semantic checks are reproducible without saves. Full gameplay,acoustic and pixel acceptance requires genuine live work and original inputs;it is not established merely by cloning or compiling.
