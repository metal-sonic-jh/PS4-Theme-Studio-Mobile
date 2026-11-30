# PS4 Theme Studio Mobile 1.01

- Versión Android 1.01 (versionCode 14), conservando el identificador `com.ps4theme.studio`.
- El paquete offline `Recursos` ahora contiene únicamente 20 iconos de funciones PS4, 10 iconos transparentes de aplicaciones PS4 y dos imágenes individuales de ejemplo: fondo 1920 × 1080 e icono de tema `ICON0_PNG` 512 × 512.
- Los iconos de funciones se entregan con el fondo azul retirado y transparencia alfa para facilitar su reutilización sobre distintos fondos.
- La carpeta Recursos sigue sin generarse durante el primer inicio. La regeneración conserva el mecanismo de copia de seguridad y verificación SHA-256 previo al reemplazo.
- Se conservan por separado las posiciones de desplazamiento de Inicio, Configuración, editor y convertidores. Al volver de selectores o después de reconstruir pantallas, se restaura la página correspondiente.
- Los acordeones del editor guardan su estado abierto/cerrado por tema y sección.
- Se incorpora el control de transparencia de tarjetas y paneles en Configuración (45–100 %). No cambia la transparencia ni los archivos exportados al tema PS4.
- Los diálogos, ventanas de recorte y cuadros de progreso comparten el tema visual oscuro de Theme Studio.
- Se conservan las bibliotecas nativas y los procesos de compilación PKG Q27, KVAG y VAGp; no se modifican los perfiles de ATRAC9/KVAG/VAGp.
