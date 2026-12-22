# Cursor Vivo 4.0 · Windows x64 Preview

Versión preliminar para probar en Windows 10 y 11 x64. Sin firma digital. Probada bajo Wine 11 en una pantalla virtual, pendiente de validación en Windows nativo. La versión estable de Linux sigue siendo 3.2.0.

Elige CursorVivo-Setup-x64.exe para instalar en tu cuenta sin permisos de administrador, o abre CursorVivo.exe directamente para probar sin instalar. Si eliges iniciar con Windows, conserva el ejecutable en la misma ubicación. Los ajustes se guardan en HKCU\Software\CursorVivo, incluso en modo portátil.

1. Agita el mouse de lado a lado. Continúa para aumentar el tamaño. Pulsa Ctrl dos veces para ir directamente al máximo. Un clic cancela la ampliación.
2. Selecciona Diario, Juegos o Presentación. Cambia los valores y pulsa Probar. Guarda antes de cambiar de perfil. Guardar oculta el panel. Pulsa el icono de la bandeja o vuelve a abrir el programa para recuperarlo.
3. Pulsa Salir antes de actualizar o desinstalar desde Aplicaciones. El desinstalador elimina las preferencias y la entrada de inicio automático.

La capa ampliada deja pasar los clics y mantiene el cursor original visible. Puede verse una punta pequeña. Smart Contours y la red neuronal funcionan localmente. Las imágenes intermedias se limitan a 1024 px por lado y la capa a 2048 px. Los cursores animados muestran un fotograma. Podrían cambiar los colores de cursores invertidos o faltar los que dibujan algunos juegos. El modo Juegos comprueba si la ventana ocupa la pantalla. Pendiente probar escalas mixtas, juegos y monitores múltiples. No incluye los halos, exclusiones ni la carga SVG de Linux.

## Compilación

En Ubuntu con MinGW-w64 para x86_64 y NSIS, ejecuta ./windows/build.sh desde el repositorio. El resultado se guarda en windows/out. Ejecuta CursorVivo.exe /test para comprobar el gesto, descartar movimiento recto y renderizar flecha, mano y texto a 30×. El código de salida 0 indica éxito. El panel, la persistencia de ajustes, el doble Ctrl y la instalación y desinstalación se comprobaron por separado en Wine.
