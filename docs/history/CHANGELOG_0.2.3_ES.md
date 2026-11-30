# PS4 Theme Studio Mobile 0.2.3 — Galería y redimensionado

## Cambios
- Selector de fotos del sistema Android, filtrado a `image/*`, en todos los puntos de selección de imágenes.
- Fondos del tema normalizados a PNG RGBA 1920 × 1080 con recorte centrado 16:9.
- Iconos de función normalizados a PNG RGBA 128 × 128.
- Iconos de contenido normalizados a PNG RGBA 512 × 512 y variante adicional 660 × 660 con sufijo `_4k`.
- Los iconos se ajustan dentro de un lienzo transparente; no se recortan.
- El manifiesto registra dimensiones originales y generadas, modo de ajuste y ruta de variante.
- Al restablecer un icono, también se elimina su variante 660 × 660.
- La cancelación de la galería limpia el destino pendiente.

## Perfil de referencia
Las dimensiones 1920 × 1080, 512 × 512 y 660 × 660 proceden del análisis del tema estático MIMI-TYPH creado con Modded Warfare. El tamaño 128 × 128 de iconos de función es provisional y procede de la referencia del creador original recuperado; debe confirmarse contra otro tema que sí tenga `texture/function_icon`.

## Limitaciones
- Entrega de código fuente Android; no se adjunta APK compilada.
- No se ha compilado en Code on the Go ni probado todavía en un dispositivo Android.
- El selector usa Photo Picker en Android 13+ y `ACTION_GET_CONTENT` filtrado a imágenes como alternativa en Android 11/12.
- Esta actualización no añade todavía la generación de GP4/PKG.
