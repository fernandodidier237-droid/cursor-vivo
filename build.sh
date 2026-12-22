#!/bin/sh
set -eu
cd "$(dirname "$0")"
gcc -O2 -Wall -Wextra "$@" cursor.c -o cursor-vivo.new -lX11 -l:libXfixes.so.3 -l:libXrender.so.1 -lm $(pkg-config --cflags --libs gio-2.0)
mv cursor-vivo.new cursor-vivo
