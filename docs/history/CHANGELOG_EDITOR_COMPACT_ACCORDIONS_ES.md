# PS4 Theme Studio Mobile 0.3.2 — Editor compacto

## Cambios
- Reorganiza el editor en paneles desplegables compactos: Fondos, Imágenes del tema, Audio del tema, Restablecer recursos, Funciones adicionales, Identidad del tema, Compilador y Archivos del proyecto.
- Los paneles comienzan contraídos para que la vista previa del tema y las categorías principales ocupen menos espacio; cada panel muestra una breve descripción y un indicador de expansión.
- Mantiene las acciones y rutas existentes dentro de sus respectivas categorías. No modifica los motores ATRAC9, KVAG, VAGp ni la generación del PKG.
- Traduce los botones de vista previa al español y elimina un encabezado redundante dentro del panel de Fondos.
- El contenido de los paneles se expande en el mismo editor, sin reconstruir la pantalla, por lo que no fuerza el desplazamiento al inicio.

## Validación
- Revisión estática de Kotlin: no se detectaron errores de sintaxis.
- No se ha ejecutado una compilación Android ni una prueba visual en teléfono para este cambio. Debe compilarse en CoGo y comprobarse antes de instalar.
