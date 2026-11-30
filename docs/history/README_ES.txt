# PS4 Theme Studio Mobile 0.3.2 — VAG Engine Stage 2 Patch

## Objetivo

Parche independiente de estabilidad para el flujo:

MP3 -> MediaCodec Android -> PCM16 temporal -> libthemevag.so -> KVAG/IMA SSI

No modifica el motor ATRAC9 (`themeaudio`), el motor PKG ni `CMakeLists.txt`.
No implementa HE-VAG.

## Archivos incluidos

Reemplazar estos cinco archivos dentro de la raíz del proyecto:

- `app/src/main/java/com/ps4theme/studio/audio/Mp3PcmDecoder.java`
- `app/src/main/java/com/ps4theme/studio/audio/Mp3ToKvagConverter.java`
- `app/src/main/java/com/ps4theme/studio/audio/NativeVagEngine.java`
- `app/src/main/cpp/vag/src/themevag_jni.cpp`
- `app/src/main/cpp/vag/src/kvag_encoder.cpp`

`kvag_encoder.h` y `app/src/main/cpp/CMakeLists.txt` no necesitan cambios.

## Cambios principales

- Limpia los buffers de entrada del MediaCodec antes de leer cada paquete.
- Comprueba límites de buffers PCM y alineación de PCM_FLOAT/PCM16.
- Añade timeout de 60 segundos si el decodificador deja de avanzar.
- Cierra el PCM temporal antes de informar éxito y elimina salidas parciales ante errores.
- Valida rutas y crea el directorio padre de salida desde el conversor Java.
- Protege tamaños de vectores intermedios y frames de salida en el encoder.
- Conserva la cabecera KVAG de 14 bytes, IMA SSI y el orden estéreo L/R existente.
- Publica el archivo final mediante temporal único en el mismo directorio y `rename()` atómico.
- Reporta el número real de frames de salida también para mono.

## Límite de memoria del encoder

El encoder limita las muestras intermedias a 32 Mi muestras y la salida a 16 Mi frames. Esto reduce el riesgo de asignaciones excesivas en Android. La duración máxima depende de la frecuencia de entrada y de la conversión de canales; para el perfil estéreo de 44.1 kHz equivale aproximadamente a seis minutos.

El JNI conserva una validación general de tamaño de archivo y además limita las muestras antes de reservar el vector PCM; el límite efectivo de entrada para este encoder móvil es 32 Mi muestras (64 MiB de PCM16).

## Aplicación

1. Haz una copia de seguridad de la carpeta del proyecto.
2. Descomprime el ZIP.
3. Copia las rutas incluidas conservando la estructura de carpetas y acepta reemplazar los cinco archivos.
4. No reemplaces `libthemeaudio.so`, `libthemepkg.so`, `libc++_shared.so` ni otros binarios.
5. Recompila `themevag` con la configuración NDK que ya utilizaste.
6. Después compila la app completa y prueba con una copia de un MP3.

## Verificación pendiente

Este ZIP es un parche de código; no contiene bibliotecas `.so` precompiladas ni APK. Aunque las correcciones son estáticas, todavía hay que compilar en el entorno Android NDK del proyecto y ejecutar una prueba MP3 -> KVAG. La compatibilidad final de reproducción debe confirmarse en PS4.

## Reversión

Restaura los cinco archivos originales desde la copia de seguridad. No hay cambios de CMake ni migraciones de proyecto.
