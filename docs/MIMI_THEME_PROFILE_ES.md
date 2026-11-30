# Perfil gráfico de referencia — MIMI-TYPH

El perfil se obtuvo de la inspección directa del PKG `custom theme mimi typh.pkg` (MIMI-TYPH), tema estático hecho con Modded Warfare. El contenedor fue extraído en esta revisión. SHA-256 del PKG: `f814e48740332a597375390f885f2575c19fb6b6cf83b5e24839fecb140bc018`.

| Archivo/recurso | Dimensiones | Formato/color |
|---|---:|---|
| `homescreen.png` | 1920 × 1080 | PNG RGBA |
| `functionscreen.png` | 1920 × 1080 | PNG RGBA |
| `icon0.png` | 512 × 512 | PNG RGBA |
| Iconos estándar (`browser`, `disc`, `discoverlay`, `folder`, `gallery`, `library`, `livefromps`, `shareplay`, `tvvideo`, `usbmusic`) | 512 × 512 | PNG RGBA |
| Variantes de esos diez iconos con sufijo `_4k` | 660 × 660 | PNG RGBA |
| `preview.png` | 1039 × 607 | PNG RGBA |

## Reglas implementadas en 0.2.5

- Fondos: salida exacta 1920 × 1080, recorte centrado a 16:9 (`CENTER_CROP`).
- Iconos de contenido: salida 512 × 512 y variante 660 × 660 (`*_4k.png`), ambas con ajuste completo sobre transparencia (`CONTAIN`).
- Iconos de función: salida base 128 × 128 y variante `_glow.png` 152 × 152; esta pareja está especificada por la documentación técnica del formato PS4, pero no se pudo medir en MIMI porque el PKG no contiene `texture/function_icon`.
- Todo se exporta como PNG ARGB/RGBA para conservar los canales alfa.

**Importante:** el nombre `_4k` es la convención observada en el tema, pero esos archivos miden 660 × 660; no son imágenes 3840 × 2160. El perfil no se declara universal para todas las variantes de temas PS4.

## Revisión directa del PKG MIMI-TYPH (0.2.5)

El PKG `custom theme mimi typh.pkg` se extrajo y se inspeccionó en esta revisión. Se encontraron exactamente diez PNG de contenido y diez variantes `_4k`:

| Archivo | Uso |
|---|---|
| `browser.png` | Navegador |
| `disc.png` | Recurso base para contenido de disco |
| `discoverlay.png` | Capa gráfica relacionada con el contenido de disco |
| `folder.png` | Carpeta |
| `gallery.png` | Galería |
| `library.png` | Biblioteca |
| `livefromps.png` | Live from PlayStation |
| `shareplay.png` | Share Play |
| `tvvideo.png` | TV y vídeo |
| `usbmusic.png` | Música USB |

**Aclaración importante:** `disc.png` y `discoverlay.png` no representan dos aplicaciones diferentes. Son dos recursos complementarios del icono de disco. Ambos pueden sustituirse como archivos del tema; el editor ahora presenta una única tarjeta Disco y, al tocarla, pregunta cuál de los dos recursos se quiere cambiar. La documentación de temas PS4 advierte que la personalización de discos requiere ambos recursos para contemplar los estados con y sin miniatura.

El paquete MIMI no contiene la carpeta `texture/function_icon`; por tanto, no se usó como referencia visual para los iconos de funciones. Para esa sección se recuperaron los nueve slots de iconos del formato PS4 y sus archivos `*_glow.png`.
