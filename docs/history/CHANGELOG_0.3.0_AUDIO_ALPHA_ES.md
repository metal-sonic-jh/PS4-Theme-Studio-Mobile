# PS4 Theme Studio Mobile 0.3.0-alpha — Motor de audio

## Añadido
- Sección **AUDIO DEL TEMA** dentro del editor.
- Selección de archivos `.vag` mediante el selector de documentos Android.
- Opciones ATRAC9: 72/96/120/144/168/192 kbps y bucle de música.
- Conversión offline KVAG/IMA SSI → PCM → ATRAC9 mediante JNI/C++.
- Salida `sound/bgm_home.at9` con actualización de `<homebgm-enable>True</homebgm-enable>`.
- Validación básica de RIFF/WAVE ATRAC9 y escritura temporal para proteger el archivo anterior.
- Acción para retirar la música de inicio y desactivar la etiqueta en `theme.xml`.

## Compatibilidad pendiente
- El módulo actual reconoce KVAG/IMA SSI, no VAGp/PS-ADPCM ni HE-VAG.
- El código JNI/CMake está integrado como fuente, pero falta compilar `libthemeaudio.so` con el NDK de Code on the Go y probarlo en Android.
- La salida debe probarse en PS4 real; la validación Linux no garantiza compatibilidad de firmware.
- Los efectos de sonido del tema (`se_cancel.vag`, `se_cursor.vag`, etc.) se mantienen como `.vag`; no se convierten ni se renombran a `.at9` en esta fase.

## Conservado
- Editor de fondos, menú XMB y orden de iconos de 0.2.6.
- Estructura de proyectos y sistema de almacenamiento ya validados.
