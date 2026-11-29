# Software,dependencies and related work

Links identify upstream projects;no installer,SDK,ROM or third-party binary is bundled. Versions below are observed local versions,not a claim about the latest release.

| Tool | Use | Upstream |
|---|---|---|
| WinLibs MinGW-w64/GCC16.2.0,UCRT,POSIX,SEH | Current native Windows C++17 compiler | https://winlibs.com/ |
| Python3.13.15 | Extraction,recovery tooling,metadata and verification | https://www.python.org/downloads/windows/ |
| Git2.55.0.windows.5 | Source history | https://git-scm.com/downloads/ |
| GitHub CLI2.102.0 | Repository publication and verification | https://cli.github.com/ |
| CMake/Ninja | Optional source build route | https://cmake.org/ ; https://ninja-build.org/ |
| D3D11/DirectWrite/XAudio2 | Native Windows graphics,text,audio APIs | https://learn.microsoft.com/en-us/windows/win32/direct3d11/atoc-dx-graphics-direct3d-11 ; https://learn.microsoft.com/en-us/windows/win32/directwrite/direct-write-portal ; https://learn.microsoft.com/en-us/windows/win32/xaudio2/xaudio2-introduction |
| PCSX-Redux | Separate PS1 research/debugger,not the port runtime | https://github.com/pcsx-redux/pcsx-redux |
| psxrecomp | Separate research/static-recompiler work and inspection tooling,not an embedded runtime in this native port | https://github.com/RetroPortingToolKit/psxrecomp |
| Ghidra / REA | Binary analysis/research tooling | https://github.com/NationalSecurityAgency/ghidra ; https://github.com/morluto/rea |
| PSY-Q signatures | SDK identification research | https://github.com/lab313ru/psx_psyq_signatures |
| Argonaut format research | Format references and tools | https://github.com/OverSurge/PS1-Argonaut-Reverse ; https://github.com/Rartrin/ArgonautReverse |
| HP1-PS1-Tools / hptools | Resource-format research | https://github.com/mateusfavarin/HP1-PS1-Tools ; https://github.com/joshbarrass/hptools |
| Earlier HP1 decompilation | Related independent work | https://github.com/Argonaut-PS1-Reverse/hp1 |

Only Python's standard library is needed for the bundled extraction/build/audit tools. Additional historical image/audio exporters can require Pillow,NumPy or FFmpeg;they are not necessary for the native runtime build and their generated game assets are not included.

Additional software used during development/research:

- [OpenAI Codex](https://openai.com/codex/) and [Claude Code](https://claude.com/product/claude-code):coding/research assistance. No private chat history or account information is included;the cross-agent instructions are AGENTS.md/CONTINUE.md.
- [GNU GDB](https://www.gnu.org/software/gdb/):native debugger,including finite-harness crash diagnosis.
- [Pillow](https://python-pillow.org/),[NumPy](https://numpy.org/),[FFmpeg](https://ffmpeg.org/):optional historical resource inspection/export workflows. No generated game art/audio is bundled.
