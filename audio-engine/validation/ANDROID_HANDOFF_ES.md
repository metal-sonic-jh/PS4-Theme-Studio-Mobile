# Entrega del motor nativo a Code on the Go — 0.3.2-alpha

## Pruebas completadas en el entorno de desarrollo

- CMake configuró y compiló el target JNI `themeaudio` con C++17 en Linux, usando las cabeceras JNI de OpenJDK.
- Se compiló el CLI host desde las mismas fuentes de decodificador y codificador.
- Se ejecutó una muestra de entrada cuya cabecera es `KVAG`; el resultado fue un RIFF/WAVE ATRAC9 de 48 kHz, estéreo, 144 kbps y 0.272125 s.
- Se compiló `NativeAudioEngine.java`, se cargó la biblioteca host por `System.loadLibrary` y se ejecutó la llamada JNI completa; devolvió `OK|...`.
- FFprobe identificó la salida como `codec_name=atrac9`, `sample_rate=48000`, `channels=2`.

Estas pruebas validan el algoritmo, el enlace JNI y el flujo C++ en host. No son una compilación Android ARM64.

## Pasos en el teléfono

1. Extrae el ZIP y abre en COTG la carpeta raíz que contiene `settings.gradle.kts`.
2. Abre **COTG C++ Engine → C++ Compiler**.
3. Selecciona `app/src/main/cpp/CMakeLists.txt`.
4. Selecciona ABI `arm64-v8a` y compila el target compartido `themeaudio`.
5. Comprueba que aparezca `app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`. Si el complemento requiere un runtime compartido, incluye `libc++_shared.so` en esa misma carpeta solo cuando lo solicite.
6. En COTG ejecuta `:app:assembleDebug` e instala la APK.
7. En la sección **AUDIO DEL TEMA**, confirma que el estado indique que el conversor nativo está disponible.
8. Prueba con un archivo `.vag` cuya firma real sea `KVAG`; verifica que se genere `sound/bgm_home.at9`.

## Alcance de los formatos

El conversor decodifica KVAG/IMA SSI, aunque el nombre del archivo termine en `.vag`. No decodifica VAGp/PS-ADPCM ni HE-VAG en esta versión. Los efectos de tema se importan como VAG originales y no se convierten a AT9.
