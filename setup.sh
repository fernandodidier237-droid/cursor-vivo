#!/bin/bash
set -eu
cd "$(dirname "$0")"
action=$(zenity --list --title="Cursor Vivo 3.1.0" --column="Opciones" "Instalar o actualizar" "Ver versiones en GitHub" "Desinstalar" --height=290 --width=390) || exit 0
case "$action" in
 "Instalar o actualizar")
   log=$(mktemp)
   trap 'rm -f "$log"' EXIT
   if ./install.sh "$@" >"$log" 2>&1; then
     zenity --info --text="Instalación completa. Abre Cursor Vivo desde el menú. En Wayland, vuelve a iniciar sesión."
   else
     zenity --text-info --title="Error de instalación" --filename="$log"
     exit 1
   fi;;
 "Ver versiones en GitHub") xdg-open https://github.com/fernandodidier237-droid/cursor-vivo/releases;;
 "Desinstalar")
   zenity --question --text="¿Quitar Cursor Vivo? Se conservarán tus preferencias." || exit 0
   systemctl --user disable --now cursor-vivo.service || true
   id=cursor-vivo@fernandodidier237-droid
   gnome-extensions disable "$id" || true
   gnome-extensions uninstall "$id" || true
   rm -f ~/.local/share/gnome-shell/extensions/"$id"/{extension.js,metadata.json,schemas/{gschemas.compiled,io.github.cursorvivo.gschema.xml}}
   rm -f ~/.config/systemd/user/cursor-vivo.service ~/.local/share/applications/cursor-vivo.desktop
   rm -f ~/.local/share/cursor-vivo/{cursor-vivo,cursor-vivo.svg,preview.py,atlas.py,panel.py,schemas/{gschemas.compiled,io.github.cursorvivo.gschema.xml}}
   rm -f ~/.cache/cursor-vivo/{atlas.bin,atlas3.bin,lock}
   systemctl --user daemon-reload
   zenity --info --text="Cursor Vivo se ha retirado. Cierra el panel si sigue abierto.";;
esac
