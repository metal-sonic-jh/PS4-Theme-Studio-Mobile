# PS4 Theme Studio Mobile 0.2.3 — validación estática

## Cambios revisados
- Los puntos de selección de imagen invocan `MediaStore.ACTION_PICK_IMAGES` en Android 13+ y usan `ACTION_GET_CONTENT` con `image/*` como alternativa.
- No quedan invocaciones a `ACTION_OPEN_DOCUMENT` en `MainActivity.kt`.
- Los fondos del tema se convierten a PNG ARGB 1920 × 1080 usando recorte centrado.
- Los iconos de función se convierten a PNG ARGB 128 × 128 (provisional).
- Los iconos de contenido se convierten a PNG ARGB 512 × 512 y 660 × 660.
- Se conserva el canal alfa y el manifiesto registra dimensiones originales y de salida.
- La selección se copia a un archivo temporal con límite de 100 MiB y se procesa localmente, sin mantener acceso persistente al URI.
- La acción de restablecer elimina tanto la salida principal como la variante de 660 px.
- Los 70 PNG originales recuperados de Modded Warfare se conservan dentro de `assets/original_creator/`.

## Alcance y limitaciones
- La revisión de código y los chequeos estáticos no sustituyen la compilación Android.
- Este entorno no tiene Android SDK (`android.jar`), por lo que no se declara APK compilada ni prueba en teléfono.
- Falta validar en Code on the Go el Photo Picker Samsung y la salida PNG real.
- El tamaño de 128 × 128 para `function_icon` debe contrastarse con un tema de referencia que sí contenga esos archivos.
- La app continúa siendo un editor/prototipo estático; GP4/PKG todavía no está integrado.
