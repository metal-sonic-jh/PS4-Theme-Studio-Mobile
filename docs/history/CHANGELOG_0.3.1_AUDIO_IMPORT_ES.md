# PS4 Theme Studio Mobile 0.3.1-alpha — Importación de audio preparado

## Cambios

- Se reemplazó el flujo que exigía `libthemeaudio.so` por importación directa de audio ya preparado.
- Cuatro selectores independientes dentro de **AUDIO DEL TEMA**:
  - Música: `.at9` → `sound/bgm_home.at9`.
  - Cursor: `.vag` → `sound/se_cursor.vag`.
  - Confirmar: `.vag` → `sound/se_decide.vag`.
  - Cancelar: `.vag` → `sound/se_cancel.vag`.
- La app acepta nombres de origen arbitrarios; el nombre final lo asigna automáticamente.
- Validación estructural ATRAC9 (RIFF/WAVE, WAVE_FORMAT_EXTENSIBLE, `fmt ` y `data`).
- Validación de firma VAG (`KVAG` o `VAGp`). El contenido de audio se copia sin transcodificación.
- Reemplazo protegido con archivo temporal y copia de respaldo; quitar cada recurso individualmente.
- Al instalar la música se activa `homebgm-enable`; al quitarla se desactiva.
- Se conserva el editor de imágenes, el diseño y el orden XMB de 0.2.6.
- El código nativo de `audio-engine/` permanece en el proyecto para una futura actualización, pero no es requerido ni llamado por esta versión.

## Límites

- No incluye conversión VAG/KVAG a AT9.
- No incluye compilador GP4/PKG ni `param.sfo` generado.
- Este paquete es fuente; no se generó APK en el entorno de trabajo.
- La validación de formato no sustituye una prueba de reproducción en PS4. Los VAG deben ser recursos compatibles con los temas PS4.
