# Cambios — PS4 Theme Studio Mobile 0.2.5

## Menú de funciones
- Se ajustó la fila para distribuir los elementos de forma uniforme a lo ancho del escenario.
- Se alineó el orden a la captura aportada: PlayStation Store, Notificaciones, Amigos, Mensajes, Party, Perfil, Trofeos, Ajustes y Alimentación.
- El elemento seleccionado se muestra ampliado y su etiqueta aparece una sola vez debajo de la fila.
- Store y Perfil se mantienen como referencias visuales fijas; no se exponen como iconos reemplazables de `function_icon`.
- Comunidades y Eventos se conservan como slots editables adicionales, porque el formato PS4 los contempla aunque no estén en la captura.

## Iconos de contenido MIMI
- Se inspeccionó el PKG MIMI-TYPH de la Biblioteca y se verificaron diez PNG de contenido 512 × 512 más sus variantes `_4k` 660 × 660.
- El editor ya no presenta `discoverlay.png` como una aplicación aparte: forma pareja con `disc.png`.
- Al tocar Disco, el usuario elige entre editar el recurso base `disc.png` o la capa `discoverlay.png`.
- Se mantienen ambos recursos como archivos independientes, cada uno con salida PNG de 512 × 512 y `_4k` de 660 × 660.

## Iconos de función
- Los nueve slots de función escriben sus nombres PS4 reales en `texture/function_icon`.
- Cada importación genera dos salidas: PNG normal 128 × 128 y PNG `_glow` 152 × 152.
- Ambas salidas se vuelven a leer desde disco y se verifican después de moverlas a su destino final.

## Se conserva
- Proyectos y almacenamiento bajo `Download/Themes Files/`.
- Photo Picker Android, protección contra importaciones demasiado grandes y verificación de PNG de 0.2.4.
- Operación local/offline. No se añade todavía generación de `param.sfo`, GP4 o PKG.

## Validación
Se ejecuta `tools/verify_0_2_5.py`. Es una validación estática del código y del empaquetado de fuentes, no una compilación Android ni una prueba en PS4.
