# Informe de cambios — PS4 Theme Studio Mobile 0.1.1

## Base
Se tomó como base `PS4_Theme_Studio_Mobile_0.1.0_STORAGE_TEST_r1`, revisión que el usuario confirmó que compiló correctamente en Code on the Go y cuya estructura de proyectos apareció en la ruta esperada.

## Funciones añadidas
1. Barra superior con menú emergente de dos opciones exactas: `Temas` y `Crear`.
2. Acceso independiente a `Configuración` mediante botón de engranaje.
3. Lista inicial de proyectos guardados cuando no hay proyecto activo.
4. Tarjeta por proyecto con nombre, ruta, fecha de modificación y botón `Especificar`.
5. Ajustes persistentes para cinco paletas de color.
6. Campos de color hexadecimal personalizado para acento y fondo.
7. Selector de imagen de fondo; la imagen elegida se copia a `Download/Themes Files/.app-settings/`.
8. Acción para quitar la imagen de fondo.
9. Fondo visual implementado mediante un `FrameLayout` con imagen, oscurecimiento y contenido desplazable.

## Funciones preservadas
- Ruta `Download/Themes Files`.
- Creación de carpetas de tema y subcarpetas `sce_sys`, `sound`, `texture/background`, `texture/function_icon` y `texture/content_icon`.
- `project.json` y `theme.xml`.
- Importación de imágenes a `imports/` dentro del proyecto.
- Validación del nombre de proyecto y reapertura desde la lista.
- Ausencia del permiso `INTERNET`.

## Limitaciones explícitas
- No incorpora compilación GP4 ni PKG.
- No genera `param.sfo` vacío.
- No se ha compilado en este contenedor por ausencia de Android SDK / `android.jar`.
- Las comprobaciones automatizadas de este paquete verifican estructura, rutas y presencia de elementos de UI en el código; no reemplazan la prueba de `:app:assembleDebug` ni la comprobación visual en el teléfono.

## Nota de almacenamiento
Se conserva el método de permiso especial `MANAGE_EXTERNAL_STORAGE` ya probado en el dispositivo del usuario. Los proyectos permanecen en la carpeta pública solicitada; las preferencias de color se guardan en preferencias privadas y la imagen de fondo dentro de una subcarpeta oculta `.app-settings` que no se confunde con un proyecto porque no contiene `project.json`.
