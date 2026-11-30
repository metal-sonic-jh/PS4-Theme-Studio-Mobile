# Revisión de integración — PS4 Theme Studio Mobile 1.00

## Orden de integración

1. Base: `PS4-Theme-Studio-Mobile-1.00.zip` (source original del repositorio privado).
2. Primer parche: `PS4_Theme_Studio_Mobile_1.00_REVISED_SOURCE.zip` (catálogos de idiomas, recargas de bibliotecas, correcciones de Gradle, pruebas y documentación).
3. Segundo parche: `PS4_Theme_Studio_Mobile_1.00_VISUAL_PATCH.zip` (estilo de diálogos, selector de idioma y recortador).

El segundo ZIP es un proyecto completo. La comparación de su árbol con `REVISED_SOURCE` mostró solo dos archivos diferentes: `MainActivity.kt` y `AUDITORIA_1.00_ES.md`; por tanto, ya contenía el primer parche.

## Ajustes adicionales de esta integración

- Los diálogos ahora colorean también el texto de mensaje según la paleta activa.
- El fondo y la lista de los diálogos aplican el color ARGB personalizado y el porcentaje configurado en «Transparencia de los cuadros».
- Se mantiene el acento de paleta para botones, selección y zoom del recortador.
- `compileSdk` se ajustó a 36 para el SDK de AndroidIDE; `targetSdk` permanece en 34.
- Se mantuvieron `versionName = 1.00` y `versionCode = 16`.
- El script de construcción del motor PKG detecta NDK estándar side-by-side y el diseño AndroidIDE/COTGX.

## Comprobaciones ejecutadas

- `tools/verify_1_00.py`: 26/26.
- `tools/verify_visual_dialogs.py`: 11/11.
- `tools/verify_layout.py`: aprobado.
- `tools/verify_theme_colors.py`: aprobado.
- XML: 6 archivos bien formados.
- Scripts shell: todos pasan `bash -n`.
- `run_pkg_candidate_pipeline_selftest.sh`: aprobado.
- `run_pkg_project_payloads_selftest.sh`: aprobado.
- `run_vag_encoder_selftests.sh`: KVAG y VAGp aprobados.
- `run_pkg_sfo_identity_reader_selftest.sh`: aprobado con Clang del entorno de revisión.
- `run_pkg_system_entry_payloads_q23_selftest.sh`: aprobado.
- `run_pkg_special_candidate_pipeline_selftest.sh`: aprobado.
- También se aprobaron las pruebas de cifrado/escritura de cuerpo PKG, construcción de candidato y finalización de digest.
- Los binarios nativos incluidos son ELF Android ARM64 y exportan las funciones JNI que carga la aplicación.

## Pendiente antes de darlo por finalizado

No se generó una APK desde este entorno: aquí no están instalados Android SDK ni NDK. La compilación real debe hacerse en AndroidIDE, con sincronización Gradle y `assembleDebug`. Después hay que instalar y probar en el teléfono: selector de idioma, recorte, cinco paletas, color personalizado, transparencia, conversores y generador PKG.

El aviso de `THIRD_PARTY_NOTICES.md` permanece vigente: la autorización para redistribuir algunos recursos gráficos heredados de PS4 Theme Creator v1.3 no está verificada. Debe resolverse antes de publicar el APK o repositorio para terceros.
