# Límite ATRAC9 para música de temas PS4

La conversión de música del tema ofrece únicamente **72, 96, 120 y 144 kbps**. El máximo es **144 kbps**: el usuario confirmó que los archivos generados por encima de ese bitrate no se escuchan al reproducir el tema en su PS4.

El límite está aplicado en todas las capas relevantes:

- Selector de bitrate de `MainActivity.kt`.
- Validación JNI y opciones del codificador ATRAC9.
- Valores predeterminados del motor (144 kbps).
- Validador semántico del proyecto PKG, que acepta 72/96/120/144 y rechaza 168/192 kbps.

La prueba de integración del proyecto crea muestras ATRAC9 de los cuatro perfiles admitidos y comprueba que 168 y 192 kbps se rechacen. Una prueba adicional ejecuta la codificación real en host para los cuatro perfiles válidos y confirma el rechazo de los dos perfiles superiores.

No se modifica la codificación KVAG ni los motores independientes KVAG/VAGp.
