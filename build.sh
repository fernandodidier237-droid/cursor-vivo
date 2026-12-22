#!/bin/sh
set -eu
cd "$(dirname "$0")"
gcc -O2 -Wall -Wextra "$@" cursor.c -o cursor-vivo.new -lX11 -l:libXfixes.so.3 -l:libXrender.so.1 -lm
mv cursor-vivo.new cursor-vivo
