# Cursor Vivo

¿Perdiste el puntero entre ventanas? Agita el mouse de lado a lado para encontrarlo. El cursor empieza a crecer hasta 4× y, si sigues cambiando de dirección, alcanza 15×. Al parar, vuelve suavemente a su tamaño normal.

El efecto conserva la forma del puntero y su punto de clic. Si pasas de un enlace a un campo de texto, la mano ampliada cambia a una barra. Al pulsar un botón del mouse, la ampliación termina.

## Compatibilidad

Probado en Zorin OS 18.2 con GNOME 46, X11 y compositor activo. Requiere una sesión X11 con systemd de usuario. Wayland no está soportado. Puedes comprobar tu sesión con `echo "$XDG_SESSION_TYPE"`.

## Instalación en Zorin OS o Ubuntu

Desactiva antes otras extensiones que amplíen el cursor, como Wiggle. Desde la carpeta del repositorio, ejecuta:

```sh
sudo apt install build-essential libx11-dev libxfixes-dev libxrender-dev python3-gi python3-gi-cairo python3-cairo gir1.2-rsvg-2.0
./install.sh
```

El instalador compila el programa, genera las imágenes localmente y activa el servicio al iniciar sesión. Ejecuta el instalador sin sudo.

## Calidad de imagen

Con el cursor configurado a 24 píxeles, el programa reconoce los diseños de Adwaita y Catppuccin Mocha Mauve por sus píxeles. Busca Adwaita en `/usr/share/icons/Adwaita` y Catppuccin en `~/.local/share/icons/catppuccin-mocha-mauve-cursors`. Los temas no se incluyen.

Catppuccin usa sus SVG locales para generar imágenes a 4×, 8× y 15×. Adwaita aprovecha su versión de 96 píxeles. Si no encuentra una coincidencia, amplía la imagen actual, que puede verse menos nítida. Repite la instalación si actualizas el tema.

## Control del servicio

```sh
systemctl --user status cursor-vivo
systemctl --user stop cursor-vivo
systemctl --user start cursor-vivo
```

## Prueba visual opcional

Con el servicio activo, instala `xdotool` y `gir1.2-gtk-3.0`. Ejecuta `/usr/bin/python3 prueba15.py`. La prueba mueve el puntero durante unos segundos sobre una ventana temporal y muestra los tamaños en la terminal. Evita usar el mouse hasta que termine.

## Desinstalación

```sh
systemctl --user disable --now cursor-vivo.service
rm ~/.config/systemd/user/cursor-vivo.service
rm ~/.local/share/cursor-vivo/cursor-vivo ~/.local/share/cursor-vivo/atlas.bin
systemctl --user daemon-reload
```

## Licencia

[MIT](LICENSE). Los temas de cursor mantienen sus propias licencias.
