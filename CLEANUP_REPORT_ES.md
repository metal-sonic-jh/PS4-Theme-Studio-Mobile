# Informe de limpieza y documentación — 1.00

- Eliminada la caché local `.kotlin/` (regenerable).
- Eliminados 24 ejecutables ELF precompilados de pruebas que estaban sueltos en la raíz. Se conservan sus fuentes, scripts y fixtures bajo `tests/`, `tools/` y `ref/`.
- Reubicados documentos históricos de etapas, validaciones y changelogs desde la raíz a `docs/history/`; no se borró su contenido.
- Conservadas las carpetas de código, motores, bibliotecas JNI, assets, scripts, pruebas y archivos de referencia.
- Añadidos `README.md`, `BUILDING_ES.md`, `THIRD_PARTY_NOTICES.md` y licencias de terceros pertinentes en `LICENSES/`.
- No se modificó deliberadamente código Kotlin/Java/C++ ni los binarios `.so` existentes.

## Límites de la auditoría

La procedencia de las implementaciones ATRAC9 y las referencias VAG está documentada por los encabezados y notas existentes. La historia del PKG/PFS documenta una implementación C++ independiente basada en el comportamiento/formato de LibOrbisPkg, no una copia de sus fuentes C#. No se realizó una comparación exhaustiva de cada línea con cada upstream. Los assets rescatados de PS4 Theme Creator v1.3 no incluyen prueba de licencia o permiso de redistribución.

Esta limpieza no es una validación de compilación. No se ha afirmado que el APK compile ni que el PKG generado supere una prueba en consola en esta revisión.
