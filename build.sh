#!/bin/sh
# One 32-bit .exe for Windows XP .. 11, no DLLs needed. MSYS2: pacman -S mingw-w64-i686-gcc
cd "$(dirname "$0")" && mkdir -p out || exit 1
export PATH="/c/msys64/mingw32/bin:$PATH"
cp sprites/sprites.bin sprites/pet.ico out/ && printf '1 RCDATA "sprites.bin"\n2 ICON "pet.ico"\n' > out/pet.rc && (cd out && windres pet.rc -O coff -o pet_res.o) || exit 1
gcc -std=c99 -O2 -Wall -Wextra -march=i686 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -mwindows -static -s -Wl,--subsystem,windows:5.01 -Wl,--major-os-version,5 -Wl,--minor-os-version,1 \
  -Isprites -o "out/Hex Girl.exe" src/pet.c out/pet_res.o -lgdi32 -luser32 -lshell32 -lwinmm && ls -la "out/Hex Girl.exe"
