Q27.1.2 — Corrección de rutas libc++ y compilador NDK para AndroidIDE

APLICACIÓN
1. Mantén el proyecto Q27 actual como base.
2. Copia este ZIP a Download si hace falta.
3. Ejecuta:

   unzip -o "/storage/emulated/0/Download/PS4_Theme_Studio_Q27_1_2_NDK_LIBCXX_FIX.zip" -d "$PROJECT"

   chmod 755 tests/run_pkg_sfo_identity_reader_selftest.sh \
     tests/build_themepkg_q27_android.sh \
     tests/run_pkg_real_theme_project_pipeline_test.sh

Este ZIP contiene los archivos directamente bajo tests/; no crea una carpeta adicional con el nombre del proyecto.

QUÉ CORRIGE
- Runner del lector SFO: Clang NDK, --target, --sysroot, libc++ headers, libc++_shared y LD_LIBRARY_PATH.
- Build de libthemepkg.so: mismos parámetros explícitos de libc++ y carga del driver Clang.
- Runner de integración: mismo tratamiento NDK/libc++ para su ejecutable de pruebas.
- Los ejecutables de pruebas se escriben en almacenamiento privado temporal (TMPDIR/HOME), no dentro de Download.

ALCANCE
- No modifica fuentes .cpp/.h del motor.
- No cambia la ABI 6.
- No modifica libthemeaudio.so, CMakeLists de audio, ATRAC9, VAG, KVAG ni conversión de audio.
