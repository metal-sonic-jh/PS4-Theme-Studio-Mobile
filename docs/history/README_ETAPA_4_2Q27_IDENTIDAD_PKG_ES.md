# Q27 — identidad del proyecto como fuente de verdad del PKG

Parche incremental para `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`.

## Problema confirmado

La prueba `run_pkg_real_theme_project_pipeline_test.sh` usaba el Content ID fijo `UP0001-MSJH00000_00-METALSONICTHEME0` cuando `CONTENT_ID` no estaba definido. El runner podía cargar los archivos reales de otro proyecto y aun así empaquetarlos bajo ese Content ID. Eso explica el encabezado Metal Sonic del archivo `Q26_DEBUG_CANDIDATE.pkg` construido por esa prueba; no prueba que el botón de la app haya usado ese ID.

Además, el pipeline nativo aceptaba por separado el Content ID solicitado y los bytes de `sce_sys/param.sfo`, sin exigir que `CONTENT_ID` y `TITLE_ID` dentro del SFO coincidieran con la identidad solicitada.

## Correcciones

1. Se expone `read_param_sfo_string_field()` usando el parser PSF estricto ya empleado por el motor de digest.
2. Antes de crear cualquier candidato real, `pkg_real_theme_project_pipeline.cpp` lee `CONTENT_ID` y `TITLE_ID` del `PARAM.SFO` del proyecto, exige que `CONTENT_ID` sea exactamente el Content ID solicitado y comprueba que el Title ID embebido coincida. Una discrepancia rechaza la compilación antes de ensamblar el PKG.
3. El runner de integración ya no tiene valores predeterminados de Metal Sonic. Si `CONTENT_ID` no se exporta, obtiene el Content ID directamente del `sce_sys/param.sfo` del proyecto. El test incluye una regresión negativa que intenta usar otro Content ID válido y exige que el motor lo rechace.
4. El archivo de salida predeterminado del runner es genérico y queda dentro de `THEME_ROOT/GP4/`.
5. Las sugerencias nuevas de Content ID combinan cuatro caracteres legibles y un sufijo SHA-256 de 48 bits; evita las colisiones comunes que producía truncar todos los nombres a sus primeros 16 caracteres. Los proyectos ya existentes conservan su identidad guardada, salvo que el usuario la edite.
6. La app valida Title ID y Content ID antes de regenerar `PARAM.SFO`, GP4, PFS externo o PKG; el wrapper Java también rechaza formatos incorrectos.
7. Se incrementa el ABI del motor de 5 a 6. El build Q27 recompila `libthemepkg.so` antes de `preBuild` de Gradle mediante el NDK configurado en AndroidIDE. El conversor `libthemeaudio.so` y sus fuentes no se modifican.

## Compilación en AndroidIDE

El build Gradle de la APK ejecuta automáticamente `tests/build_themepkg_q27_android.sh` antes de empaquetar la app. Requiere que `ANDROID_HOME` apunte al SDK del proyecto, y que esté disponible el NDK de AndroidIDE en `$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk`. Si el terminal necesita definirlo manualmente:

```bash
export ANDROID_HOME="/data/data/com.itsaky.androidide/files/home/android-sdk"
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
export TARGET="aarch64-unknown-linux-android24"
bash tests/build_themepkg_q27_android.sh
./gradlew assembleDebug
```

La tarea Gradle también invoca el script automáticamente. El script de nombre antiguo `build_themepkg_q25_android.sh` se conserva como alias y construye Q27.

## Pruebas

Prueba aislada del lector de campos PSF (host o Android):

```bash
bash tests/run_pkg_sfo_identity_reader_selftest.sh
```

Prueba de proyecto real en Android, después de aplicar el parche y con el PFS externo ya generado para ese mismo proyecto:

```bash
unset CONTENT_ID
unset PASSCODE
CXX="$CXX" SYS="$SYS" TARGET="$TARGET" \
THEME_ROOT="$THEME_ROOT" OUTER_PFS="$OUTER_PFS" \
OUTPUT_PKG="$THEME_ROOT/GP4/Q27_DEBUG_CANDIDATE.pkg" \
bash tests/run_pkg_real_theme_project_pipeline_test.sh
```

El resultado debe indicar `CONTENT_ID_USED=` con el valor leído de ese `PARAM.SFO`, `PASS` para el rechazo del Content ID ajeno, 16 digest checks aprobados, cero fallidos y `RESULT=PASS`. El archivo producido por este runner sigue siendo una prueba de pipeline/debug: no afirma firma retail de Sony ni compatibilidad de instalación. Para probar la APK, debe generarse desde el botón de la propia app y verificarse que el Content ID del encabezado coincide con `project.json` y `sce_sys/param.sfo`.

## Alcance preservado

No se cambian los perfiles de entradas especiales, el formato del PFS externo, los valores del conversor de audio, ATRAC9, VAG, KVAG o IMA SSI. No se modifica ni se sustituye el `libthemepkg.so` precompilado a ciegas: la tarea Q27 lo reconstruye desde las fuentes con el NDK del teléfono.
