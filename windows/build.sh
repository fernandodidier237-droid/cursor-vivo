#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
x86_64-w64-mingw32-windres --codepage=65001 -O coff app.rc out/resources.o
${CC:-x86_64-w64-mingw32-gcc} -std=gnu11 -Wall -Wextra -O3 -Werror -Wl,--no-insert-timestamp -static -s -municode -mwindows -D_UNICODE -D_WIN32_WINNT=0x0A00 main.c out/resources.o -o out/CursorVivo.exe -lgdi32 -lshell32 -ladvapi32
makensis -V2 setup.nsi
