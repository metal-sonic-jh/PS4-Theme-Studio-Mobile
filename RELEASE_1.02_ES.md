# PS4 Theme Studio Mobile 1.02

- `versionName`: `1.02`
- `versionCode`: `18` (continúa la secuencia publicada después de 1.01 / 17).
- Identificador Android: `com.ps4theme.studio`.

## Novedades y correcciones

- Importación de imágenes de distintas resoluciones para fondos, `PIC1_PNG`, `ICON0_PNG` e iconos del tema.
- Recortador con desplazamiento y zoom, con protección de límites para imágenes muy pequeñas y áreas de recorte en los bordes.
- Escalado de pixel art con vecino más cercano y sin interpolación borrosa; ajuste de variantes de iconos a sus dimensiones de destino.
- Al guardar `PIC1_PNG`, se sincroniza `texture/preview.png`; se comprueba de nuevo antes de generar GP4/PKG.
- Se limita la memoria utilizada al decodificar imágenes grandes y se manejan errores de recorte sin cerrar la aplicación.
- Fondos principal y de funciones opcionales; se mantienen las imágenes obligatorias del tema y los archivos estructurales necesarios para generar el paquete.
- Conversión y gestión de audio KVAG/VAGp y conversión ATRAC9 hasta **144 kbps**.
- Vista previa de archivos ATRAC9 mediante el decodificador LibAtrac9 integrado, convirtiendo la salida a WAV para reproducirla en Android.
- Corrección del avance de frames ATRAC9 de tamaño variable dentro de superframes, evitando truncamientos durante la decodificación.
- Mejoras de validación y generación de PKG, sincronización de recursos y manejo de errores.

## Privacidad y registros

La versión pública no crea archivos de diagnóstico ATRAC9 ni registros persistentes de depuración. Los errores de vista previa se comunican mediante el estado de la interfaz y mensajes de la aplicación.

## Verificación

Las pruebas automatizadas de regresión de imágenes, escalado pixel-art, diálogos, validadores y motores nativos se conservan en `tools/` y `tests/`. Las pruebas estáticas no sustituyen la compilación final ni las pruebas funcionales en un dispositivo Android y una PS4 compatibles.

## Alcance

Esta versión crea **temas estáticos**. La investigación de temas dinámicos no se presenta como una función disponible. El motor de PKG es independiente y no representa una firma oficial de Sony.
