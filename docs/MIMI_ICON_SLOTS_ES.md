# Mapa de slots de iconos PS4 — MIMI-TYPH y menú de funciones

## Contenido (`texture/content_icon/`)

| Archivo de salida | Dimensión base | Variante observada en MIMI | Entrada en la app |
|---|---:|---:|---|
| `browser.png` | 512 × 512 | `browser_4k.png` 660 × 660 | Navegador |
| `disc.png` | 512 × 512 | `disc_4k.png` 660 × 660 | Disco: icono base |
| `discoverlay.png` | 512 × 512 | `discoverlay_4k.png` 660 × 660 | Disco: capa superpuesta |
| `folder.png` | 512 × 512 | `folder_4k.png` 660 × 660 | Carpeta |
| `gallery.png` | 512 × 512 | `gallery_4k.png` 660 × 660 | Galería |
| `library.png` | 512 × 512 | `library_4k.png` 660 × 660 | Biblioteca |
| `livefromps.png` | 512 × 512 | `livefromps_4k.png` 660 × 660 | Live from PlayStation |
| `shareplay.png` | 512 × 512 | `shareplay_4k.png` 660 × 660 | Share Play |
| `tvvideo.png` | 512 × 512 | `tvvideo_4k.png` 660 × 660 | TV y vídeo |
| `usbmusic.png` | 512 × 512 | `usbmusic_4k.png` 660 × 660 | Música USB |

`disc.png` y `discoverlay.png` son dos recursos de la misma familia de contenido de disco, no dos aplicaciones distintas. Ambos se pueden reemplazar; el editor pregunta cuál editar para que no se confundan. Para una personalización completa se conservan ambos.

## Funciones (`texture/function_icon/`)

| Archivo | Slot | PNG normal | PNG al seleccionar |
|---|---|---:|---:|
| `notification.png` / `notification_glow.png` | Notificaciones | 128 × 128 | 152 × 152 |
| `friend.png` / `friend_glow.png` | Amigos | 128 × 128 | 152 × 152 |
| `community.png` / `community_glow.png` | Comunidades | 128 × 128 | 152 × 152 |
| `event.png` / `event_glow.png` | Eventos | 128 × 128 | 152 × 152 |
| `message.png` / `message_glow.png` | Mensajes | 128 × 128 | 152 × 152 |
| `party.png` / `party_glow.png` | Party | 128 × 128 | 152 × 152 |
| `trophy.png` / `trophy_glow.png` | Trofeos | 128 × 128 | 152 × 152 |
| `setting.png` / `setting_glow.png` | Ajustes | 128 × 128 | 152 × 152 |
| `power.png` / `power_glow.png` | Alimentación | 128 × 128 | 152 × 152 |

El formato documenta los nueve slots y sus versiones de resplandor. El PKG MIMI inspeccionado no contiene `texture/function_icon`, así que estos recursos no se atribuyen a MIMI.

## Elementos fijos de la captura

La fila del usuario muestra PlayStation Store y Perfil entre los elementos de funciones. No pertenecen a la lista de nueve archivos `function_icon` admitidos en el formato; por eso la previsualización los muestra como contexto fijo y no ofrece botones de importación para ellos.

Fuente de la extracción MIMI: `custom theme mimi typh.pkg` (SHA-256 `f814e48740332a597375390f885f2575c19fb6b6cf83b5e24839fecb140bc018`). Se inspeccionaron 20 PNGs bajo `texture/content_icon/`; no existe `texture/function_icon/` en ese paquete.
