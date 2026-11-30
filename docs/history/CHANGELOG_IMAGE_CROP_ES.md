# PS4 Theme Studio Mobile 0.3.2 — Selector de encuadre de imágenes

## Cambios
- Se añadió un diálogo de vista previa con controles horizontal y vertical para elegir la zona de la imagen que se conservará.
- El selector se aplica a los fondos del editor (1920×1080), iconos de contenido/función y variantes generadas, ICON0 (512×512), PIC1 (1920×1080) y el fondo de pantalla de la aplicación.
- Las imágenes se decodifican con muestreo adaptativo calculado sobre el área real del recorte, evitando cargar fotos enormes completas en memoria cuando no es necesario.
- Los archivos finales se guardan en PNG con dimensiones exactas. El fondo de la aplicación se optimiza a 1920×1080.
- Se rechazan imágenes por debajo de las dimensiones mínimas requeridas; no se amplían automáticamente.
- Cancelar el diálogo conserva el recurso anterior y limpia los temporales.

## Límites de validación
- Se revisó estáticamente el código Kotlin y la estructura del ZIP.
- No se pudo ejecutar `assembleDebug` en este entorno porque Gradle Wrapper necesita descargar Gradle y el entorno no tiene conexión a `services.gradle.org`.
- La compilación Android y las pruebas en teléfono/PS4 quedan pendientes de realizar en CoGo.
- No se modificaron los motores ATRAC9, KVAG, VAGp ni el motor del compilador PKG.
