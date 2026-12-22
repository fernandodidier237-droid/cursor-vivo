#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ "$(id -u)" = 0 ] || [ "${XDG_SESSION_TYPE:-}" != x11 ]; then
    echo 'Ejecuta este instalador como usuario normal en una sesión X11.' >&2
    exit 1
fi
./build.sh "$@"
/usr/bin/python3 atlas.py
dest="$HOME/.local/share/cursor-vivo"
units="$HOME/.config/systemd/user"
mkdir -p "$dest" "$units"
install -m755 cursor-vivo "$dest/cursor-vivo.new"
install -m644 atlas.bin "$dest/atlas.new"
mv "$dest/cursor-vivo.new" "$dest/cursor-vivo"
mv "$dest/atlas.new" "$dest/atlas.bin"
install -m644 cursor-vivo.service "$units/"
systemctl --user daemon-reload
systemctl --user enable cursor-vivo.service
systemctl --user restart cursor-vivo.service
