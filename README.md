# Cursor Vivo 2.0

Agita el mouse de lado a lado para localizar el puntero. Cada cambio de dirección lo hace crecer un poco más. Cuando paras, recupera su tamaño normal. Si cruzas de un enlace a un campo de texto, la mano se transforma en una barra sin perder el punto de clic.

## Preferencias

Abre **Cursor Vivo** en el menú de aplicaciones. Puedes pausar el efecto, configurar un máximo entre 2× y 30×, cambiar la sensibilidad y elegir cuánto dura la ampliación y su animación. Los cambios se aplican al instante. **Probar sobre el puntero** muestra el máximo seleccionado sin necesidad de agitar el mouse.

El ajuste inicial es 15×, con sensibilidad 5 de 10, 330 ms de espera y 220 ms de animación.

## Compatibilidad

| Sesión | Implementación | Pruebas |
|---|---|---|
| X11 con compositor | Servicio de usuario con XFixes y XRender | Zorin OS 18.2, dos monitores |
| GNOME 46 Wayland | Extensión de GNOME Shell | Sesión virtual con movimiento simulado y vista previa |

La extensión de Wayland es experimental. No se ha probado en hardware con escalas distintas por monitor. Otros compositores Wayland no son compatibles. Comprueba tu sesión con `echo "$XDG_SESSION_TYPE"`.

## Instalación en Zorin OS 18 o Ubuntu 24.04 con GNOME

Desactiva otras extensiones que amplíen el cursor, como Wiggle. Instala las dependencias y ejecuta el instalador **sin sudo**.

```sh
sudo apt install git build-essential pkg-config libglib2.0-dev libx11-dev libxfixes-dev libxrender-dev python3-gi python3-gi-cairo python3-cairo gir1.2-rsvg-2.0 gir1.2-adw-1
git clone https://github.com/fernandodidier237-droid/cursor-vivo.git
cd cursor-vivo
./install.sh
```

En X11, el servicio arranca inmediatamente. En GNOME 46 también se prepara la extensión para la próxima sesión Wayland. Si instalas primero en Wayland y luego pasas a X11, vuelve a ejecutar el instalador desde X11. El panel requiere libadwaita 1.4 o superior.

## Calidad de imagen

X11 detecta el tema y tamaño de GNOME, busca el tema en las carpetas de iconos del usuario y del sistema y añade Adwaita como alternativa. Si encuentra dibujos SVG compatibles en `cursors_scalable`, como los de Catppuccin, genera imágenes a 4×, 8× y 15× para cursores de hasta 64 píxeles. Por encima de 15× se amplía la imagen de mayor resolución. Con temas de mapas de bits usa el tamaño disponible que mejor coincide.

Los diseños se reconocen por sus píxeles. Los cursores personalizados sin coincidencia y la extensión Wayland amplían la imagen activa, por lo que pueden perder nitidez. No se incluyen temas ni imágenes de terceros.

## Diagnóstico en X11

```sh
systemctl --user status cursor-vivo
journalctl --user -u cursor-vivo -n 20
```

Para la prueba visual opcional, instala `xdotool` y `gir1.2-gtk-3.0`. Ejecuta `/usr/bin/python3 prueba15.py` con la configuración inicial. La prueba mueve el puntero por una ventana temporal, muestra los tamaños y restaura la posición. No uses el mouse durante esos tres segundos.

## Desinstalación

```sh
systemctl --user disable --now cursor-vivo.service
gnome-extensions uninstall cursor-vivo@fernandodidier237-droid
rm -f ~/.config/systemd/user/cursor-vivo.service ~/.local/share/applications/cursor-vivo.desktop
rm -f ~/.local/share/cursor-vivo/{cursor-vivo,atlas.py,panel.py,schemas/gschemas.compiled,schemas/io.github.cursorvivo.gschema.xml}
rm -f ~/.cache/cursor-vivo/{atlas.bin,lock}
systemctl --user daemon-reload
```

Si solo instalaste la versión Wayland, omite los comandos de systemd.

## Licencia

[MIT](LICENSE). Los temas de cursor mantienen sus propias licencias.
