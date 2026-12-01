# Harry Potter and the Philosopher’s Stone (PS1) on Windows

This repository contains the C++17 source for the native Windows port of the PAL PlayStation game, its reverse-engineering tools and campaign research. The current engine is r713. After the mirror book, Harry crossed doorway 139 and reached entrance 5 of M144. The original intro started the troll chase. The next playable target is the escape to M184. [Troll chase evidence](docs/verification/m144-troll-start/run.json) · [Current status](STATUS.md)

## Build and play

On Windows x64, install Python 3.10+ and MinGW-w64 and add the compiler's bin directory to PATH. From the repository root, run the following in PowerShell. Supply your own European PAL disc and select English.

```powershell
python tools/verify_snapshot.py
python tools/build.py --compiler g++
python tools/hp1_assets/extract_hp1.py --cue "C:/my-disc/HP1.cue"
python tools/hp1_assets/prepare_menu.py
./build/native-pc-main.exe . --profile ./local-data/player
```

The game stores this player's preferences and save in `local-data/player`. The shipped program uses D3D11, DirectWrite and XAudio2. The campaign is still in development. [Recovery and dependencies](RECOVERY.md)

## Continue development

- [Инструкция для продолжения порта на русском](CONTINUE_PORT_RU.md). Verify the chase trace with `python -X utf8 tools/reverse/troll_trace.py docs/verification/m144-troll-start`.
- [Current task](CONTINUE.md) and [campaign research](docs/CAMPAIGN.md). Check the recorded mirror run on a fresh checkout with `python -X utf8 tools/reverse/mirror_trace.py docs/verification/m142-mirror-dispatch`. The report verifies all five events from cutscene 31 through the return of control.
- [Engine](engine/full-src) and [production source list](engine/sources.json). These are shared by the public repository and private recovery mirror.
- [Research tools](tools/reverse), [map transitions](research/campaign/transitions.json) and [EU ASL catalog](research/catalog/opcodes.tsv). Decoding script contents requires the extracted original game.
- [Historical research](docs/history), [earlier validation](docs/validated) and [unfinished cold-start work](research/pending/cold-title/status.json).

[Public source and notes](https://github.com/wericool/hp1-ps1-reverse-notes) · [Owner’s private mirror](https://github.com/wericool/hp1native-port) · [Attribution and material boundaries](NOTICE.md)
