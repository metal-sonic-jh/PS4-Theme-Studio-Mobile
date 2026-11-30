# Compilar el motor de audio en Code on the Go — 0.3.2

## Archivo CMake correcto

Abre **COTG C++ Engine → C++ Compiler** y selecciona exactamente:

`app/src/main/cpp/CMakeLists.txt`

No selecciones `audio-engine/CMakeLists.txt`: esa configuración es para la herramienta de pruebas host, no para la biblioteca JNI que consume la app Android.

## Configuración

- ABI: `arm64-v8a`.
- Target de CMake: `themeaudio` (biblioteca compartida).
- El nombre generado por CMake debe ser `libthemeaudio.so`.
- La carpeta de destino en el proyecto es `app/src/main/jniLibs/arm64-v8a/`.

El CMake compila `themeaudio_jni.cpp`, `kvag_decoder.cpp` y el codificador ATRAC9 (`at9_encoder.cpp`, `at9_snd0.cpp`, `at9_tables.cpp`) con C++17. No copies el `.so` a `assets/` ni a `libs/`; Android Gradle empaqueta automáticamente las bibliotecas que estén dentro de `app/src/main/jniLibs/<ABI>/`.

Si el plugin requiere un runtime C++ compartido, exporta `libc++_shared.so` en la misma carpeta ABI. No lo añadas si el plugin ya enlaza el runtime estáticamente o si no lo requiere: evita duplicar bibliotecas.

## Comprobación antes de crear la APK

Debe existir:

`app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`

Después vuelve a compilar la app con `:app:assembleDebug`, instala la APK y abre la sección **AUDIO DEL TEMA**. El estado debe indicar que el conversor nativo está disponible. Si no está, comprueba el nombre, ABI y ubicación del `.so`.

## Flujo de uso

1. Toca **VAG → AT9**.
2. Selecciona un `.vag` o `.kvag` que comience con la firma binaria `KVAG` (IMA SSI).
3. Elige bitrate y bucle.
4. La app convierte en segundo plano y valida la salida ATRAC9.
5. Se instala como `sound/bgm_home.at9` y se activa `homebgm-enable` en `theme.xml`.

El conversor no acepta VAGp/PS-ADPCM ni HE-VAG en esta versión. Para esa compatibilidad hará falta implementar y probar un decodificador específico.
