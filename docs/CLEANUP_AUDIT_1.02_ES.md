# Auditoría de limpieza — PS4 Theme Studio Mobile 1.02

## Identidad de la publicación

- `versionName`: `1.02`
- `versionCode`: `18`
- `MainActivity.APP_VERSION`: `1.02`
- Catálogo de localización `appVersion`: `1.02`
- La secuencia pública continúa desde `1.01` / `versionCode 17`.
- El alcance de esta publicación sigue siendo la creación de temas estáticos.

## Correcciones aplicadas

- Sincronizado `README_ES.md` con el README español actual; ya no describe la antigua versión `0.3.2-alpha`.
- Corregido `appVersion` del catálogo de localización, que todavía indicaba `1.04`.
- Renombrado el ZIP interno de recursos a `ps4_theme_studio_resources.zip`, evitando que el nombre de un paquete de recursos antiguo parezca la versión de la aplicación.
- Actualizada la referencia al recurso en `MainActivity.kt`.
- Corregida la ruta de compilación indicada por el error de `NativeAudioEngine`: ahora apunta al CMake/NDK integrado en `app/src/main/cpp`.
- Corregido `verify_ui_update.py`, que intentaba ejecutar un verificador inexistente.
- Añadidas las 19 cadenas que faltaban a los once catálogos secundarios. Los doce catálogos secundarios contienen ahora los mismos 517 identificadores; el español sigue siendo el idioma base.
- Simplificada la respuesta de éxito JNI del generador PKG: se retiraron los contadores internos de digest/firma que no consume la interfaz.
- Mejorada la publicación del WAV temporal del decodificador ATRAC9: el archivo previo ya no se elimina antes de intentar el `rename` atómico; si la publicación falla, se conserva el archivo anterior.
- Añadidas reglas `.gitignore` para caché y bytecode Python.

## Limpieza aplicada

- Eliminadas las copias de respaldo de desarrollo bajo `backups/`.
- Eliminados `__pycache__` y archivos `.pyc` generados.
- Eliminados verificadores de versiones intermedias `0.2.x`, `0.3.x`, `1.00` y el verificador erróneo de `1.03`.
- Retenidos únicamente los verificadores funcionales y de identidad aplicables a la fuente actual.
- Eliminados los utilitarios puntuales de volcado de entradas PKG y auditoría Q19 que no forman parte de la aplicación.
- Eliminados archivos duplicados de prueba de firma que estaban en la raíz y ya existían en sus ubicaciones correctas.
- Retirada la nota de investigación ATRAC9 `1.03`, que contradecía la integración del decodificador incluida en esta fuente.
- Reubicados informes, validaciones y notas de versiones antiguas en `docs/history/`; se conservan como registro histórico y no describen la versión actual.
- Corregido el registro histórico público de 1.01 para reflejar `versionCode 17` (el archivo archivado anterior indicaba 14, que correspondía a una compilación previa).
- Reubicados informes antiguos de validación del motor de audio en `docs/history/audio-engine/validation/`.

## Diagnóstico y registros

- No hay un escritor persistente de `atrac9_decoder.log` ni una función `appendAt9Diagnostic` en la aplicación.
- La interfaz no recibe los contadores internos de diagnóstico de digest/firma en la respuesta de éxito JNI.
- Se mantienen las pruebas de regresión y los registros de errores no persistentes necesarios para detectar fallos. No se eliminaron comprobaciones de seguridad ni validaciones del generador PKG.

## Verificaciones realizadas en esta auditoría

- Verificador de publicación 1.02.
- Verificador general de actualización.
- Verificación del editor de colores.
- Verificación de diálogos con paleta: 11/11.
- Verificación de estructura y rutas del proyecto.
- Regresiones del recortador y pipeline de imágenes: 29/29.
- Escalado pixel-art: 5/5.
- Self-test de fuentes/preflight del proyecto PKG: PASS, incluidos los perfiles ATRAC9 de 72/96/120/144 kbps y rechazo de 168/192 kbps.
- Self-test del pipeline PKG: PASS, 16 comprobaciones de digest, 0 fallos y 2 saltos previstos.
- Compilación de sintaxis C++ (`-fsyntax-only`) para los dos adaptadores JNI modificados: PASS.
- ZIP de recursos internos: integridad comprobada.

## Pendiente antes de publicar

La auditoría estática y los self-tests host no sustituyen una compilación Android ARM64 ni una prueba funcional en el teléfono. Como se modificaron JNI, localización y el nombre del recurso interno, hay que generar de nuevo la APK y comprobar en AndroidIDE la vista previa ATRAC9, el flujo de audio y la generación PKG antes de crear el commit/tag público `v1.02`.
