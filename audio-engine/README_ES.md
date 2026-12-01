# Motor de audio PS4 Theme Studio Mobile — 0.3.0-alpha

## Qué hace este módulo

Implementa una conversión local, sin internet y sin FFmpeg en tiempo de ejecución:

`KVAG (.vag) → PCM flotante → ATRAC9 → RIFF/WAVE (.at9)`

El decodificador reconoce contenedores **KVAG / IMA SSI** con firma `KVAG`, cabecera little-endian de 14 bytes y audio mono o estéreo. El codificador ATRAC9 produce audio estéreo a 48 kHz, con bitrate seleccionable (72, 96, 120 o 144 kbps) y opción de bucle. En la interfaz de la app, el destino está fijado a `sound/bgm_home.at9`.

**Compatibilidad actual:** KVAG/IMA SSI. No confundir con VAGp/PS-ADPCM ni HE-VAG de algunas herramientas/juegos de PS4. Esos formatos se quedan fuera de esta primera alfa y requieren sus decodificadores propios.

## Compilar para Android (Code on the Go)

Las fuentes JNI/C++ ya están colocadas en `app/src/main/cpp/`, con el `CMakeLists.txt` en esa carpeta. El nombre de salida esperado es `libthemeaudio.so`.

1. Instala el complemento oficial **NDK Installer** desde el Plugin Manager de Code on the Go. Sus notas de lanzamiento indican que instala NDK+CMake y crea una plantilla Android con C++, JNI y CMake.
2. Para compilar este proyecto existente, usa una herramienta C++/CMake que apunte a `app/src/main/cpp/CMakeLists.txt`. Si tienes instalado el complemento **COTG C++ Engine (`cotg-ndk`)**, su pestaña C++ Compiler compila proyectos CMake para `arm64-v8a` y deposita el `.so` en `app/src/main/jniLibs/arm64-v8a/`. Ese complemento está en el repositorio de complementos, pero actualmente el índice del repositorio aclara que todavía no aparece listado en la galería pública.
3. El resultado debe llamarse `libthemeaudio.so` y quedar en `app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`.
4. Reconstruye la APK. `NativeAudioEngine` carga `themeaudio` mediante JNI.

Si el IDE permite ejecutar CMake manualmente, los parámetros del NDK son `ANDROID_ABI=arm64-v8a` y `ANDROID_PLATFORM=android-30` o superior, usando el `android.toolchain.cmake` que viene dentro del NDK. El módulo tiene como mínimo Android API 30, igual que la app.

Referencias de herramientas: [NDK Installer oficial](https://github.com/appdevforall/addons/tree/main/plugins/NDK-Installer) · [COTG C++ Engine](https://github.com/appdevforall/addons/tree/main/cotg-ndk).

## Parámetros y límites

- Bitrates admitidos: 72, 96, 120 y 144 kbps. 144 kbps es el máximo probado para reproducción de música de temas en PS4.
- La interfaz propone 144 kbps y bucle activado inicialmente.
- Se conserva el nivel de origen; se aplica un limitador de pico a -2 dBTP.
- Se remuestrea a 48 kHz y se genera ATRAC9 estéreo.
- Entrada máxima en la JNI: 64 MiB.
- El núcleo PSGFX conserva su límite de salida de 2 MiB procedente de la herramienta PS5. Para temas de larga duración habría que revisarlo con una referencia PS4 antes de modificarlo.
- La conversión escribe un temporal y publica el `.at9` solo tras validar el contenedor RIFF/WAVE.

## Pruebas realizadas

La implementación fue compilada y probada en Linux con los tres `.vag` que llegaron en `sound.zip` de MIMI-TYPH. Para cada archivo, el PCM del decodificador KVAG propio se comparó byte a byte con el PCM extraído por FFmpeg; los tres coinciden exactamente. Después, los tres audios se codificaron a ATRAC9 a 144 kbps; FFprobe reconoció sus cabeceras y FFmpeg pudo decodificarlos sin errores.

Estas pruebas validan los datos de entrada KVAG y el codificador en host. **Todavía no equivalen a una prueba en la PS4**: el audio generado debe probarse en la consola real antes de declararlo compatible al 100%.

## Licencias

El port C++ del codificador ATRAC9 procedente de PS5 AT9 Converter está bajo GPL-3.0-or-later. Las tablas ATRAC9 de LibAtrac9 mantienen su licencia MIT. Se conservan los avisos del proyecto y se incluye una copia de GPLv3 en `LICENSE-GPL-3.0.txt`. Antes de distribuir una APK con esta biblioteca integrada, revisa las obligaciones de distribución de la GPL y acompaña el binario con el código fuente correspondiente.
