# Hex Girl desktop pet

Hex Girl, the Rosetta OS mascot, dancing on your Windows desktop as a GBA-style pixel sprite.

- One `.exe`, nothing to install: Windows XP up to Windows 11 (32-bit, no DLLs).
- Drag her anywhere with the left mouse button. Double click: pause / dance. Right click: size, pause, always on top, quit.
- She remembers where you left her (`Hex Girl.ini` next to the exe).

Download `Hex Girl.exe` from the [releases](../../releases).

Built on Windows 10; checked that every Windows function it calls exists on XP, but not run on a real XP machine yet.

## Build

`./build.sh` in MSYS2 with the 32-bit compiler (`pacman -S mingw-w64-i686-gcc`) makes `out/Hex Girl.exe`.

`sprites/` is the finished sprite: 512 frames, 81 x 87, 30 colours, run-length packed. `src/pack.py` + `src/sprite.py` are
the tools that made it from full-size renders of her dance (the renders and her model are not in this repo).

Part of [Rosetta OS](https://github.com/yuyoi/Akai-S2000-Rosetta-OS). MIT license.
