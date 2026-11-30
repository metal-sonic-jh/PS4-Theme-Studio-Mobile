# PS4 Theme Studio Mobile 0.2.1-r1

Corrección puntual a partir del error reportado al compilar en Code on the Go.

- En `HorizontalScrollView`, se reemplazó `fillViewport` por `isFillViewport`, que es el nombre de propiedad Kotlin generado por los métodos `isFillViewport()` y `setFillViewport(boolean)` de Android.
- No se modificaron las vistas previas, selectores de imágenes, metadatos ni el almacenamiento de proyectos.
- `versionName` actualizado a `0.2.1-r1-modded-warfare-preview` para identificar la revisión.

Esta corrección estática no sustituye la compilación en Code on the Go; se debe ejecutar `:app:assembleDebug`.
