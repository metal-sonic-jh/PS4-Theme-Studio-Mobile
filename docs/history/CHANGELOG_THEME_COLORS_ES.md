# PS4 Theme Studio Mobile 0.3.2 — Colores editables del tema

## Funciones añadidas

- Nueva sección plegable **COLORES DEL TEMA** en el editor de cada tema.
- Selector de la paleta oficial `themecolor` con sus ocho valores documentados (0–7): azul, rosa, rojo, azul marino, gris oscuro, dorado, azul acero claro y morado.
- Editor independiente para los seis campos ARGB de `theme.xml`:
  - `fontcolor`: color del texto.
  - `fontshadowcolor`: sombra del texto.
  - `focuscolor`: color de enfoque/selección.
  - `homescreen-dimmer`: filtro de la zona superior del inicio.
  - `functionscreen-dimmer`: filtro de la pantalla de funciones.
  - `titlename-dimmer`: filtro detrás del nombre del título.
- Selector de color nativo sin dependencias externas, con controles A/R/G/B de 0 a 255 y muestra previa del color resultante.
- Validación estricta del índice de paleta (0–7) y del formato `#AARRGGBB`.
- Escritura protegida de `theme.xml`: archivo temporal, copia de seguridad y reemplazo atómico. Se preserva el resto del XML y se ignoran ejemplos dentro de comentarios XML.
- Cada cambio actualiza `project.json` y refresca el editor.

## Evidencia de los temas PS4 proporcionados

Se inspeccionaron los cuatro `theme.xml` de Mimi, Haze y las dos variantes Slime Rancher. Mimi y Haze usan `themecolor=1` (rosa); las variantes Slime usan `themecolor=0` (azul). Los valores de texto, sombra, enfoque y dimmers son distintos entre temas, incluyendo colores completamente transparentes (`#00000000`) y filtros translúcidos (`#14FFFFFF`). Esto confirma que deben editarse por separado y conservar el canal alfa.

## Integración y compatibilidad

- El origen de estos ajustes es `theme.xml`, que ya forma parte del proyecto estático y del contenido empaquetado.
- El validador semántico nativo ya exige los seis campos ARGB y comprueba su formato hexadecimal de ocho dígitos; no fue necesario modificar el motor Q27, GP4, PFS ni PKG.
- No se modificaron `libthemeaudio`, ATRAC9, KVAG, VAGp, JNI ni los conversores.
- La base de código de esta actualización es `VISUAL_CROP_FULL` más `PHONE_PS4_CROP_PATCH`, aplicados en ese orden. El parche de teléfono aporta el `MainActivity.kt` probado más reciente.

## Verificación realizada

- Integridad ZIP de los dos archivos de código comprobada antes de integrar.
- Los cuatro XML extraídos se analizaron; todos tienen paleta dentro de 0–7 y los colores presentes usan `#AARRGGBB`.
- Se comprobó el caso especial de Slime Rancher: `fontshadowcolor` aparece como ejemplo comentado y el actualizador debe insertar un elemento real, sin editar el comentario.
- Se verificaron estáticamente los controles, la validación y el reemplazo protegido del XML.
- **Pendiente:** ejecutar `assembleDebug` en AndroidIDE y probar un PKG con los colores elegidos en la PS4. Esta entrega no afirma validación en hardware para la nueva función.
