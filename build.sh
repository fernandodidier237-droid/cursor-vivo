#!/bin/sh
set -eu
cd "$(dirname "$0")"
gcc -O3 -Wall -Wextra "$@" cursor.c -o cursor-vivo.new -lX11 -l:libXfixes.so.3 -l:libXrender.so.1 -lm -l:libXrandr.so.2 -l:libgdk_pixbuf-2.0.so.0 -I/usr/include/gdk-pixbuf-2.0 $(pkg-config --cflags --libs gio-2.0)
mv cursor-vivo.new cursor-vivo
