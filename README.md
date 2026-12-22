> **Windows x64 · 4.0 Preview 2** — [Instalación, pruebas y limitaciones](windows/README.md). La guía siguiente corresponde a Linux.

# Cursor Vivo 3.2.0 — Smart Contours

![Simulación de la ampliación y el halo](docs/gesto.gif)

Agita el mouse de lado a lado para localizar el puntero. Cada cambio de dirección lo hace crecer un poco más. Cuando paras, recupera su tamaño normal. Si cruzas de un enlace a un campo de texto, la mano se transforma en una barra sin perder el punto de clic.

[![Buy Me a Coffee](docs/coffee.svg)](https://buymeacoffee.com/elfurbos)

Los aportes aún no están habilitados.

## Preferencias

Abre **Cursor Vivo** en el menú de aplicaciones. Puedes pausar el efecto, configurar un máximo entre 2× y 30×, cambiar la sensibilidad y elegir cuánto dura la ampliación y su animación. Los cambios se aplican al instante. **Probar sobre el puntero** muestra el máximo seleccionado sin necesidad de agitar el mouse.

El ajuste inicial es 15×, con sensibilidad 5 de 10, 330 ms de espera y 220 ms de animación.

### Perfiles y accesibilidad

- **Trabajo, Juegos y Presentación** guardan ajustes independientes. La primera actualización conserva los valores previos en Trabajo.
- **Doble Ctrl** muestra el máximo sin agitar. El panel permite desactivarlo.
- Elige entre cinco animaciones, activa un halo de color y pulsa la ilustración para ver una simulación. El botón de prueba actúa sobre el puntero real.
- El crecimiento adaptable responde a la velocidad de los movimientos alternos. El ajuste de monitor tiene en cuenta la altura de la pantalla al iniciar el gesto.
- El modo gaming bloquea el efecto en cualquier ventana activa de pantalla completa. Para otras excepciones escribe clases de ventana separadas por comas. En X11 puedes averiguarlas con `xprop WM_CLASS`.
- En X11 el contraste automático elige el color del halo según la luminosidad de un píxel al iniciar el gesto. El color se procesa localmente.
- El panel sigue la apariencia del sistema y el idioma español o inglés. El botón de actualización abre la versión publicada en GitHub. No se descarga ni ejecuta código automáticamente.

## Compatibilidad

| Sesión | Implementación | Pruebas |
|---|---|---|
| X11 con compositor | Servicio de usuario con XFixes y XRender | Zorin OS 18.2, dos monitores |
| GNOME 46 Wayland | Extensión de GNOME Shell | Sesión virtual con movimiento simulado y vista previa |

La extensión de Wayland es experimental. No se ha probado en hardware con escalas distintas por monitor. Otros compositores Wayland no son compatibles. Comprueba tu sesión con `echo "$XDG_SESSION_TYPE"`.

## Instalación en Zorin OS 18 o Ubuntu 24.04 con GNOME

Desactiva otras extensiones que amplíen el cursor, como Wiggle. Instala las dependencias y ejecuta el instalador **sin sudo**.

```sh
sudo apt install git build-essential pkg-config libglib2.0-dev libx11-dev libxfixes-dev libxrender-dev libxrandr-dev libgdk-pixbuf-2.0-dev zenity python3-gi python3-gi-cairo python3-cairo gir1.2-rsvg-2.0 gir1.2-adw-1
git clone https://github.com/fernandodidier237-droid/cursor-vivo.git
cd cursor-vivo
./setup.sh
```

Para actualizar, ejecuta `git pull --ff-only` y luego `./setup.sh` desde el repositorio. También puedes usar `./install.sh` directamente. Cierra y vuelve a abrir el panel tras actualizar.

En X11, el servicio arranca inmediatamente. En GNOME 46 también se prepara la extensión para la próxima sesión Wayland. Si instalas primero en Wayland y luego pasas a X11, vuelve a ejecutar el instalador desde X11. El panel requiere libadwaita 1.4 o superior.

## Calidad de imagen

X11 detecta el tema y tamaño de GNOME, busca el tema en las carpetas de iconos del usuario y del sistema y añade Adwaita como alternativa. Si encuentra dibujos SVG compatibles en `cursors_scalable`, como los de Catppuccin, genera bajo demanda imágenes a 4×, 8×, 15× y 30× para cursores de hasta 64 píxeles. Con temas de mapas de bits usa el tamaño disponible que mejor coincide.

Los diseños se reconocen por sus píxeles. Los cursores personalizados sin coincidencia y la extensión Wayland amplían la imagen activa, por lo que pueden perder nitidez. No se incluyen temas ni imágenes de terceros.

## Diagnóstico en X11

```sh
systemctl --user status cursor-vivo
journalctl --user -u cursor-vivo -n 20
```

Para la prueba visual opcional, instala `xdotool` y `gir1.2-gtk-3.0`. Ejecuta `/usr/bin/python3 prueba15.py` con la configuración inicial. La prueba mueve el puntero por una ventana temporal, muestra los tamaños y restaura la posición. No uses el mouse durante esos tres segundos.

## Desinstalación

Cierra el panel y elige **Desinstalar** en `./setup.sh`. Tus preferencias permanecen guardadas en GSettings.

## Licencia

[MIT](LICENSE). Los temas de cursor mantienen sus propias licencias.

## Nitidez con IA local · X11

La opción **Nitidez con IA local** está activada por defecto en el panel. El motor prioriza los SVG del tema. Si solo hay un mapa de bits y faltan píxeles, primero se intenta reconstruir los contornos de iconos pequeños de dos colores. Si el icono no cumple los criterios, una red neuronal pequeña reconstruye los bordes a partir de vecindarios de 3×3. Se aplica también a cursores de aplicaciones que no coinciden con el tema. Para limitar la memoria, la imagen intermedia no supera 1024 píxeles por lado. No puede recuperar detalles que nunca estuvieron en el original.

La inferencia se ejecuta en C, sin red ni dependencias de aprendizaje automático. El modelo se entrenó con formas geométricas sintéticas. Para regenerar los pesos de forma opcional, usa Python con PyTorch y ejecuta `python3 tools/train_edges.py` antes de compilar. No hace falta para instalar. La extensión de Wayland sigue usando la textura del compositor.
