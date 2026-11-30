# PS4 Theme Studio Mobile 0.3.2 — UI, compilador y corrección VAG Navigation

## Cambios incluidos

- Inicio sin temas: dos acciones principales, Crear tema y Convertidores VAG.
- Inicio con temas: accesos compactos en una sola fila superior y galería debajo.
- Cada tarjeta de tema incorpora menú de tres puntos con Cambiar nombre y Eliminar tema (con confirmación).
- El cambio de nombre actualiza `project.json`, el título de `theme.xml` y, si ya existe, regenera `sce_sys/param.sfo`; conserva el Content ID.
- El selector de convertidor ofrece dos destinos independientes: KVAG para música y VAGp para navegación.
- El menú superior y los menús de tres puntos usan una apariencia oscura con acento coherente con la aplicación.
- Se retiraron del editor los accesos directos de conversión MP3 → VAG/KVAG; los convertidores se abren desde Inicio.
- El bloque del compilador queda reducido a tres acciones: Generar PARAM.SFO, Generar GP4 (opcional) y Generar PKG.
- Generar PKG exige que `sce_sys/param.sfo` ya exista y no lo crea silenciosamente. El GP4 de su proceso se construye dentro de una carpeta temporal privada y se elimina al terminar; no queda guardado en GP4 Theme Files.
- Los PKG usan nombres normales basados en el nombre del tema, por ejemplo `Tema_de_prueba_numero_2.pkg`; si ya existe uno, se usa `_2`, `_3`, etc. Se eliminó el sufijo `DEBUG_CANDIDATE_<timestamp>` del nombre de archivo.
- La importación de VAGp compara SHA-256 con los archivos ya guardados en `VAG Files/VAG Navigation/`; si el mismo audio ya existe, reutiliza la copia y no crea otra duplicada.

## Límites que se conservan deliberadamente

- No se modificaron `libthemeaudio.so`, ATRAC9, el encoder KVAG, el encoder VAGp ni sus JNI.
- No se modificaron las validaciones de identidad ni las etapas internas del motor PKG.
- Cambiar el nombre del archivo PKG no cambia el perfil interno de construcción: el motor sigue generando el tipo debug/fPKG existente; no se presenta como firma retail de Sony.
- El cambio de interfaz todavía requiere compilación Android en CoGo y revisión visual en el teléfono. No se declara compilado ni probado en PS4 en esta etapa.
