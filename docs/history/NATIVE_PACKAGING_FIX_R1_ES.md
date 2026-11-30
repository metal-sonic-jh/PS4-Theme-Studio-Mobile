# Parche r1 — diagnóstico de carga de libthemeaudio.so

Este parche modifica únicamente el empaquetado de bibliotecas nativas y el identificador de versión.

## Cambio principal

En `app/build.gradle.kts` se añade:

```kotlin
packaging {
    jniLibs {
        useLegacyPackaging = true
    }
}
```

Con esto, las bibliotecas nativas se empaquetan comprimidas y Android las extrae durante la instalación. Es una prueba dirigida al error observado:

`dlopen failed: library "libthemeaudio.so" not found`

No se modifica `themeaudio_jni.cpp`, `kvag_decoder.cpp`, el codificador ATRAC9, la interfaz gráfica ni el editor XMB.

## Archivos incluidos

- `app/build.gradle.kts`: activa el empaquetado legado y sube `versionCode` a 12.
- `app/src/main/java/com/ps4theme/studio/MainActivity.kt`: sincroniza el identificador interno de versión r1.
- `audio-engine/BUILD_COTG_ES.md`: documenta la prueba de extracción.
- `tools/verify_0_3_2_audio_converter.py`: verifica la nueva configuración.

El resto de los archivos del proyecto no se incluyen en este parche. La carpeta `app/src/main/jniLibs/arm64-v8a/` y los binarios que ya compilaste no se modifican.

## Aplicación

Extrae este ZIP sobre la raíz del proyecto existente, conservando la estructura de carpetas y sobrescribiendo los archivos incluidos. No sustituyas toda la carpeta del proyecto por este parche.

Luego:

1. Comprueba que sigan presentes `app/src/main/jniLibs/arm64-v8a/libthemeaudio.so` y `libc++_shared.so`.
2. Reconstruye e instala el APK r1 desde COTG.
3. Abre **AUDIO DEL TEMA**. El resultado esperado es que el conversor aparezca disponible.

Si vuelve a fallar, el nuevo error ya no debe atribuirse automáticamente a la lógica del encoder: habrá que inspeccionar el directorio nativo instalado y las dependencias ELF del `.so` real.

## Alcance y limitación

El ZIP fuente original no incluía los binarios `.so`, y no se adjuntó el APK final. Por eso este parche no afirma haber probado el empaquetado en el teléfono. El cambio es una prueba controlada que aísla el mecanismo de extracción nativa.
