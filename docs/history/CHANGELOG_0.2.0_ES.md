# PS4 Theme Studio Mobile 0.2.0 — Editor de menús

## Cambios
- Se añade una vista previa simulada del menú de contenido y del menú de funciones de PS4.
- Se puede alternar entre ambas vistas desde dos pestañas.
- Cada vista permite asignar su propio fondo de previsualización.
- Se añaden espacios para iconos de aplicaciones y para iconos de funciones/ajustes.
- Los recursos se copian dentro de la carpeta del proyecto y se registran en `project.json` con ruta, dimensiones y tamaño.
- Se añade la ficha de identidad del tema con `TITLE_ID`, `CONTENT_ID` y `PROVIDER` (nombre del creador).
- Los metadatos se guardan localmente y sobreviven al cierre de la app.

## Límites conocidos de esta versión
- La vista PS4 es una maqueta interactiva orientativa, no es una captura exacta del firmware ni un emulador del XMB.
- Los slots y rutas son claves internas del editor. Aún no se han validado los nombres finales de todos los recursos contra cada plantilla/tema real.
- `param.sfo`, GP4 y PKG todavía no se generan. La ficha de identidad prepara los datos que necesitará el futuro generador.
- Los archivos importados se conservan en su formato de origen (PNG/JPG/WEBP); la normalización y el redimensionado final se harán en una etapa posterior, tras definir las especificaciones finales de cada recurso.
- Se preservan la carpeta `Download/Themes Files`, la lista de proyectos y las preferencias visuales de 0.1.1.
