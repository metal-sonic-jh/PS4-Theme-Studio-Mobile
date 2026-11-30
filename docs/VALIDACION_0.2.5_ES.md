# Validación estática — 0.2.5

## Elementos contrastados
- Captura de referencia de la fila de funciones aportada por el usuario.
- PKG MIMI-TYPH extraído, con diez recursos `texture/content_icon/*.png`, diez `_4k.png`, dos fondos y ausencia de `texture/function_icon`.
- Nombres de los nueve slots `function_icon` y dimensiones 128 × 128 / `_glow` 152 × 152 según documentación técnica externa del formato.

## Comprobaciones incluidas
- Orden de los elementos fijos/funciones en la previsualización.
- Existencia y separación de los nueve slots de función y diez rutas de contenido.
- Manejo de `disc.png` y `discoverlay.png` como recursos pareados con un único acceso visual.
- Escritura con nombre de archivo PS4, variantes `_4k` y `_glow`, y comprobación física de dimensiones PNG.
- Inclusión de los recursos originales para la vista previa.

## Alcance
La prueba automatizada comprueba texto/código fuente y estructura ZIP. No comprueba una compilación APK ni la ejecución Android. La comprobación pendiente es compilar en Code on the Go y verificar que los archivos terminan en `texture/content_icon/` y `texture/function_icon/` con las dimensiones descritas.
