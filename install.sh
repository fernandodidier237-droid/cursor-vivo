#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ "$(id -u)" = 0 ]; then
    echo 'Ejecuta el instalador sin sudo.' >&2
    exit 1
fi
dest="$HOME/.local/share/cursor-vivo"
units="$HOME/.config/systemd/user"
ext="$HOME/.local/share/gnome-shell/extensions/cursor-vivo@fernandodidier237-droid"
mkdir -p "$dest/schemas" "$units" "$HOME/.cache/cursor-vivo" "$HOME/.local/share/applications"
glib-compile-schemas --strict wayland/schemas
/usr/bin/python3 -c 'import gi;gi.require_version("Adw","1");from gi.repository import Adw;assert Adw.get_major_version()==1 and Adw.get_minor_version()>=4'
if [ "${XDG_SESSION_TYPE:-}" = x11 ]; then
    ./build.sh "$@"
    install -m755 cursor-vivo "$dest/cursor-vivo.new"
    mv "$dest/cursor-vivo.new" "$dest/cursor-vivo"
    install -m644 atlas.py "$dest/"
    install -m644 cursor-vivo.service "$units/"
fi
install -m644 wayland/schemas/* "$dest/schemas/"
install -m755 panel.py "$dest/"
install -m644 preview.py cursor-vivo.svg "$dest/"
cat > "$HOME/.local/share/applications/cursor-vivo.desktop" <<ENTRY
[Desktop Entry]
Type=Application
Name=Cursor Vivo
Comment=Ajustar la ampliación del puntero
Exec=/usr/bin/python3 "$dest/panel.py"
Icon=$dest/cursor-vivo.svg
Categories=Settings;Accessibility;
Terminal=false
ENTRY
if gnome-shell --version 2>/dev/null | grep -q ' 46\.'; then
    mkdir -p "$ext/schemas"
    install -m644 wayland/extension.js wayland/metadata.json "$ext/"
    install -m644 wayland/schemas/* "$ext/schemas/"
    /usr/bin/python3 - <<'PY'
from gi.repository import Gio
shell=Gio.Settings.new('org.gnome.shell')
uuid='cursor-vivo@fernandodidier237-droid'
for key in ('disabled-extensions','enabled-extensions'):
    previous=shell.get_strv(key)
    updated=[v for v in previous if v!=uuid]
    if key=='enabled-extensions': updated.append(uuid)
    if previous!=updated: shell.set_strv(key,updated)
Gio.Settings.sync()
PY
    echo 'GNOME Wayland: la extensión se cargará al iniciar la próxima sesión.'
elif [ "${XDG_SESSION_TYPE:-}" != x11 ]; then
    echo 'La extensión Wayland requiere GNOME Shell 46.' >&2
    exit 1
fi
if [ "${XDG_SESSION_TYPE:-}" = x11 ]; then
    systemctl --user daemon-reload
    systemctl --user enable cursor-vivo.service
    systemctl --user restart cursor-vivo.service
fi
