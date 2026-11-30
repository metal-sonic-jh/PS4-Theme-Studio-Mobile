# PS4 Theme Studio Mobile 0.2.4 — Verificación del redimensionamiento

## Corrección

- El PNG temporal se vuelve a leer desde disco en modo `inJustDecodeBounds` después de codificarlo.
- Si las dimensiones reales del archivo no coinciden con las del Bitmap procesado, se cancela la importación con un error explícito.
- Después de mover el archivo a `texture/`, se vuelve a comprobar el PNG final.
- La variante `_4k.png` también se verifica como 660 × 660.
- `project.json` registra `verifiedOnDisk: true` solamente después de que las salidas hayan superado las comprobaciones.
- Se mantienen nombres, rutas y reglas de ajuste: fondos 1920 × 1080; iconos de contenido 512 × 512 + 660 × 660; iconos de función 128 × 128 (provisional).

## Referencia MIMI-TYPH

Se conserva el perfil gráfico analizado del tema MIMI-TYPH: fondos 1920 × 1080, iconos estándar 512 × 512 y variantes `_4k` 660 × 660. El PKG de referencia está archivado en la Biblioteca y se usó el perfil documentado para fijar estas dimensiones.

## Estado de validación

Los verificadores estáticos comprueban el flujo de escritura y verificación. No se pudo ejecutar una compilación Android ni probar el APK en el teléfono en este entorno porque no está instalado Android SDK / `android.jar`. La prueba definitiva requiere compilar en Code on the Go y revisar las dimensiones de los PNG generados en el dispositivo.
