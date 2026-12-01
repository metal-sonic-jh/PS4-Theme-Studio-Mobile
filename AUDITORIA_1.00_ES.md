# Auditoría de fuentes — PS4 Theme Studio Mobile 1.00

Fecha: 30 de noviembre de 2026  
Versión conservada: `versionName = 1.00`, `versionCode = 16`.

## Alcance revisado

Se revisaron los flujos principales de la aplicación Android en `MainActivity.kt`, la estructura de almacenamiento y migración, el registro de proyectos, las bibliotecas de audio, el catálogo `localization/strings.json`, la configuración Gradle, los módulos JNI ARM64, los scripts de pruebas del motor PKG y las notas de distribución.

Esta es una revisión estática y de autotests disponibles en el entorno de auditoría. No equivale a una compilación Android ni a una prueba en hardware PS4.

## Cambios de esta revisión

- Añadido **Recargar temas** en Inicio, tanto con una biblioteca vacía como con proyectos existentes. Al pulsarlo, Inicio reconstruye la lista y vuelve a consultar `Download/Theme Studio Files/theme files/`.
- Añadido **Recargar archivos** en la biblioteca de música KVAG y en la biblioteca de sonidos VAGp. Cada pantalla vuelve a consultar su directorio independiente.
- Se conserva la validación de proyecto: Inicio lista carpetas con un `project.json` válido cuyo campo `format` sea `ps4-theme-studio-project`. Una carpeta extraída desde un PKG no se convierte automáticamente en proyecto editable.
- Se preservan los validadores de audio separados: `validateKvagInput` para música y `validateVagpInput` para navegación.
- Completadas las entradas de traducción faltantes y los dos textos de recarga para los 12 idiomas secundarios. Los 12 idiomas secundarios tienen el mismo conjunto de 371 entradas exactas y 126 fragmentos dinámicos traducidos; no hay valores vacíos ni diferencias de claves entre catálogos.
- Retirado del árbol el archivo `.nomedia` que contenía una ruta local absoluta; `.nomedia` quedó excluido en `.gitignore`.
- Retirada de `gradle.properties` la ruta AAPT2 específica de una instalación AndroidIDE.
- Corregidas las dependencias de enlace del script `run_pkg_candidate_pipeline_selftest.sh`.
- Actualizado el README principal en inglés, conservada la guía `README_ES.md` y archivadas notas de versiones anteriores.

## Comprobaciones aprobadas

- `python tools/verify_ui_update.py`: 21/21 comprobaciones.
- `python tools/verify_layout.py`: correcto.
- `python tools/verify_theme_colors.py`: correcto.
- `bash tests/run_vag_encoder_selftests.sh`: KVAG encode, round-trip KVAG y VAGp estéreo HEVAG aprobados.
- `tests/run_pkg_body_encryption_integration_selftest.sh`: aprobado.
- `tests/run_pkg_body_writer_selftest.sh`: aprobado.
- `tests/run_pkg_candidate_builder_selftest.sh`: aprobado.
- `tests/run_pkg_candidate_digest_finalizer_selftest.sh`: aprobado.
- `tests/run_pkg_candidate_pipeline_selftest.sh`: aprobado tras corregir sus dependencias de enlace.
- `tests/run_pkg_project_payloads_selftest.sh`: aprobado; mapeo de payloads, conservación de bytes PFS y rechazos atómicos comprobados.
- `tests/run_pkg_project_source_selftest.sh`: aprobado; inventario, preflight y rechazo de archivos obligatorios inválidos comprobados.
- `tests/run_pkg_sfo_identity_reader_selftest.sh`: aprobado.
- `tests/run_pkg_system_entry_payloads_q23_selftest.sh`: aprobado.

## Límites de la verificación

- No se generó una APK de esta revisión: el entorno de auditoría no tiene Android SDK/NDK ni una distribución/caché Gradle utilizable. La APK debe reconstruirse en AndroidIDE y probarse en el teléfono.
- No se probaron físicamente los botones en Android ni se instaló el APK revisado en una PS4.
- Algunas pruebas requieren fixtures externos no incluidos en el ZIP. Por ejemplo, la auditoría de contenedor solicita un PKG de referencia y el mapeador de proyectos solicita `THEME_ROOT`. Las comparaciones de generadores con referencias también necesitan el directorio de referencia excluido del repositorio.
- Una prueba de validación semántica compilada para el host no pudo ejecutarse debido a una incompatibilidad de versión GLIBC del entorno; no se considera aprobada.
- Los temas dinámicos, vídeo, GIF y overlays siguen fuera del alcance de esta versión.

## Atención antes de publicar

`THIRD_PARTY_NOTICES.md` indica que no se ha podido verificar una licencia o permiso expreso de redistribución para recursos gráficos recuperados de **PS4 Theme Creator v1.3** que permanecen en `app/src/main/assets/original_creator/`. Antes de distribuir públicamente el repositorio o un APK que incluya esos recursos, se debe obtener permiso de sus titulares o sustituirlos por recursos propios o con una licencia compatible.

## Ajuste visual de ventanas (30-11-2026)

- Los diálogos nativos ahora adoptan dinámicamente el color de fondo, borde, texto y color de acento de la paleta activa de la aplicación.
- Se aplica a los diálogos de selección de idioma y a los cuadros de recorte de imágenes, además del resto de diálogos que usan `dialogBuilder()`.
- Las listas de selección reciben el color de texto y el indicador de selección de la paleta; los botones usan el acento y el texto secundario de la paleta.
- El control de zoom del recortador usa el color de acento activo en vez del cian fijo del tema Android.
- La vista previa y el panel interno de recorte conservan el diseño de tarjeta de Theme Studio.
- Pendiente: compilar en AndroidIDE y comprobar visualmente las cinco paletas, los colores personalizados y los 13 idiomas en el dispositivo.
- Ajuste complementario de integración: los mensajes de AlertDialog usan el color de texto de la paleta; el fondo/lista aplica el color ARGB personalizado y el porcentaje de transparencia configurado. El nuevo `tools/verify_visual_dialogs.py` valida estáticamente esos puntos, además del selector de idioma y del recortador.

- Ajuste de entorno para AndroidIDE: `compileSdk` se fija en 36 (el SDK instalado en el entorno de trabajo del usuario); se mantiene `targetSdk = 34`, `versionName = 1.00` y `versionCode = 16`. El wrapper usa Gradle 9.6.1 y AGP 9.3.1.

- El script `build_themepkg_q27_android.sh` ahora detecta tanto el NDK empaquetado de AndroidIDE/COTGX como los NDK estándar ubicados en `Android SDK/ndk/<versión>`, seleccionando el `clang++` y el `sysroot` según la estructura.

## Estado de compilación de esta integración

La revisión estática y los autotests de host indicados arriba se ejecutaron sobre la copia integrada. No se produjo una APK en este entorno porque aquí no están instalados Android SDK ni NDK; la compilación final debe ejecutarse en AndroidIDE. La prueba visual de paletas, transparencia e idiomas también requiere el dispositivo Android.
