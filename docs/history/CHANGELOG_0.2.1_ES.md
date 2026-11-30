# PS4 Theme Studio Mobile 0.2.1 — Previsualización estilo Modded Warfare

## Cambio principal
Se reemplazó la presentación de dos paneles separados por una única escena de menú PS4, conmutada mediante los controles `Background Preview` y `Function Preview`, siguiendo el flujo visual del PS4 Theme Creator de Modded Warfare.

## Interacción
- La vista `Background Preview` presenta el fondo principal, la fila de aplicaciones y la barra superior de funciones.
- La vista `Function Preview` presenta el fondo de funciones y los iconos del área de funciones.
- Tocar directamente un icono de contenido o de función abre el selector de imágenes para cambiar ese recurso.
- Se añadieron controles para cambiar ambos fondos y restablecer iconos/fondos individualmente por grupo.
- Se conservan identidad del tema, Provider, Title ID, Content ID, carpeta del proyecto y almacenamiento de imágenes local.

## Límites
- Es una recreación visual orientativa de la interfaz PS4; no emula el firmware.
- La asignación de iconos y rutas finales se debe validar contra un tema estático real antes de compilar PKG.
- Esta versión no genera GP4, param.sfo ni PKG.
- No se añadió permiso INTERNET.
