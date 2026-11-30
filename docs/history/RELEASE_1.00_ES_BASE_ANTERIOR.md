# PS4 Theme Studio Mobile 1.00

- Versión de la aplicación actualizada a 1.00 (versionCode 13).
- Icono de aplicación integrado a partir del recurso de paleta y pincel proporcionado.
- Nuevo acceso «Generar / regenerar recursos» en el menú principal y en el inicio.
- La carpeta `Download/Theme Studio Files/Recursos/` no se crea durante el inicio normal.
- Al regenerar una carpeta existente, primero se copia a `Download/Theme Studio Files/Respaldos de recursos/` y se verifica el inventario y el contenido de cada archivo mediante SHA-256. Si el respaldo falla, no se sustituye la carpeta original.
- El paquete de recursos funciona sin conexión y conserva imágenes, iconos y hojas de referencia.
- Se conservan los motores nativos de PKG, ATRAC9, KVAG y VAGp y sus tareas de compilación.
