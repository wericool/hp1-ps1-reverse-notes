# HP1 PS1: native C++ port and reverse-engineering notes

Source-only recovery kit for the native Windows port of **Harry Potter and the Philosopher's Stone (PS1 PAL)**. C++17,D3D11,DirectWrite,XAudio2. The game is **not finished**:45% of the project readiness checklist,9/20 accepted gates. This is not the old68% address-mention metric.

To an assistant,you can say **«Продолжай делать порт»** or **"Continue the port"**. Start with [AGENTS.md](AGENTS.md),[STATUS.md](STATUS.md),and [CONTINUE.md](CONTINUE.md). Current editable sources are in `engine/full-src`,not the historical r607 notes.

## Restore and build

Install [Python](https://www.python.org/downloads/windows/) and a Windows x64 [WinLibs MinGW-w64](https://winlibs.com/) compiler. The original checked toolchain was GCC16.2.0,UCRT,POSIX,SEH. Git/GitHub links and optional research software are in [TOOLS](docs/TOOLS.md).

```powershell
python tools/verify_snapshot.py
python tools/build.py --compiler C:/toolchains/mingw64/bin/g++.exe
# Use YOUR OWN legally obtained PAL disc;no game download is provided.
python tools/hp1_assets/extract_hp1.py --cue C:/my-disc/HP1.cue
./build/native-pc-main.exe .
```

Building needs the compiler/Windows headers and libraries;no game file or historical object file is linked into the shipped program. Running/research needs your own data. See [RECOVERY](RECOVERY.md) for exact prerequisites and validation limits.

## Contents

- `engine/`:178 translation units and their runtime include closure;existing menus/HUD are reused.
- `docs/validated/`:recent precise source-recovery handoffs;`docs/validation/local-summary.json` distinguishes previously executed local checks from checks reproducible from a fresh clone.
- `data/`:function-reference metadata,ASL handler registry,and PSY-Q mappings.
- `tests/research/`:finite original-code reference tests that read your own executable;not a runtime emulator in the port.
- `work-in-progress/mode-camera/`:separate unfinished2772C camera caller candidate. It compiled locally but has not passed gameplay/original-reference acceptance.
- `docs/history/`:older notes,retained as historical research rather than current completion claims.

No disc,game executable,WAD/DAT,texture/font bitmap,audio,save,screenshot,raw ASM dump,credential or personal assistant-memory folder is included. `text_glyph_data.inc` contains only glyph IDs/Unicode/advance/blank metadata,not glyph pixels or a font atlas. Original resources are read from your own disc.

Maintainer repositories:[public source and notes](https://github.com/wericool/hp1-ps1-reverse-notes),[owner's private recovery mirror](https://github.com/wericool/hp1native-port). No access to the private mirror is necessary to build this source tree. See [NOTICE](NOTICE.md) for attribution and licensing boundaries.
