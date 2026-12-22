# Cursor Vivo 4.0 · Windows x64 · Preview 2

Versión de prueba para Windows 10 y 11 de 64 bits. Ejecutables sin firma digital. Las pruebas se hicieron con Wine 11 en un escritorio virtual. Falta probar en Windows real, especialmente pantallas con escalas distintas, juegos y cursores de aplicaciones externas. La versión publicada de Linux sigue siendo 3.2.0.

## Primer uso

- Cierra la versión anterior con **Salir**. Elige **CursorVivo-Setup-x64.exe** para instalar en tu cuenta o abre **CursorVivo.exe** para probar sin instalar. No hace falta abrir ambos.
- Agita el mouse de lado a lado. Sigue agitando para aumentar el tamaño o pulsa Ctrl dos veces para ir al máximo. Un clic detiene el efecto.
- En el perfil Diario, Juegos o Presentación puedes escribir los valores exactos. Probar aplica los valores a la sesión. Guardar conserva los cambios de los tres perfiles y oculta el panel. Si cierras sin guardar se pierden los cambios pendientes.
- Pulsa el icono de la bandeja para volver al panel. Con el botón derecho puedes pausar, reanudar o salir. Si no ves el icono, vuelve a abrir el ejecutable.
- El inicio automático es opcional. Si lo activas en la edición sin instalar, deja el ejecutable en el mismo sitio y desactiva esa opción antes de borrar el archivo.

## Novedades

- Tres efectos por perfil. Ampliación conserva la imagen del cursor activo. Ampliación y halo dibuja un aro de doble contraste alrededor del punto de clic. Solo halo mantiene el cursor original sin duplicarlo. En ese modo, el valor de ampliación controla el radio.
- Para omitir aplicaciones escribe sus nombres de ejecutable separados por comas, por ejemplo `juego.exe, editor.exe`. Pulsa Guardar. Esta lista es común a todos los perfiles. Si Windows impide consultar el proceso, la exclusión podría no aplicarse.
- El modo Juegos pausa el efecto si la ventana activa ocupa toda la pantalla. La IA y Smart Contours se ejecutan localmente en los dos modos de ampliación.
- El panel solicita escalado por monitor. La app reduce la frecuencia de consulta en reposo, libera las imágenes al terminar cada gesto y detiene el temporizador al pausar.

## Límites y desinstalación

La capa ampliada deja pasar los clics y mantiene el cursor original visible. Puede verse una punta pequeña. Para evitarla elige Solo halo. La imagen de la IA llega a 1024 px por lado y el cursor ampliado a 2048 px. Esto limita el aumento real para cursores muy grandes. Las animaciones de cursores muestran un solo fotograma. Los colores invertidos pueden cambiar. Algunos juegos dibujan cursores propios que Windows no entrega a la aplicación. No incluye la carga SVG de Linux.

Los ajustes se guardan en HKCU\Software\CursorVivo, incluso al usar el ejecutable sin instalar. El arranque opcional usa la entrada CursorVivo de la clave Run del usuario. Cierra con Salir y desinstala desde Aplicaciones para retirar el programa instalado, sus preferencias y el inicio automático.

## Compilación y pruebas

En Ubuntu con MinGW-w64 para x86_64 y NSIS, ejecuta `./windows/build.sh` desde la raíz del código. El resultado se guarda en windows/out. Para las pruebas automáticas en Windows, abre PowerShell en la carpeta del ejecutable y usa:

```powershell
(Start-Process -FilePath .\\CursorVivo.exe -ArgumentList '/test' -Wait -PassThru).ExitCode
```

La prueba muestra capas brevemente y termina sin guardar ajustes. Un resultado 0 indica éxito. Comprueba rangos, cinco curvas de animación, movimiento recto y alterno, tres efectos con flecha, mano y texto, transparencia, ubicación del punto de clic y liberación de recursos tras 300 dibujos. La prueba no reemplaza la validación manual de escalado y rendimiento.
