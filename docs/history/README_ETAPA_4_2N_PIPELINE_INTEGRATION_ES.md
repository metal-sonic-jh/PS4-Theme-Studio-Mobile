# Etapa 4.2N — Integración del pipeline PKG

Este parche añade `pkg_candidate_pipeline.{h,cpp}` como orquestador de las etapas ya probadas:

1. 4.2K: construcción estructural, cifrado de entradas y colocación del PFS externo.
2. 4.2L: finalización de digests PKG/PFS/SFO/body/SC entries.
3. 4.2M: digest exterior de cabecera y firma determinista fPKG.
4. Verificación independiente de digests y de la reproducción de cabecera.

No modifica el conversor de audio, Kotlin, Gradle, JNI ni el CMake de `themeaudio`.

## Aplicación

Extrae el ZIP en la raíz del proyecto `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`, conservando las rutas `app/` y `tests/`.

## Prueba Android ARM64

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_candidate_pipeline_selftest.sh
```

La prueba usa un fixture sintético basado en el perfil de referencia; no sobrescribe ni modifica el PKG de referencia.

## Alcance y límites

Un `RESULT=PASS` demuestra que el pipeline de construcción, finalización y validación interna funciona para el fixture. No demuestra firma retail de Sony, autenticidad Sony, compatibilidad universal ni instalación en PS4. La integración con el flujo real de proyectos/GP4/PFS y una prueba de instalación siguen pendientes.
