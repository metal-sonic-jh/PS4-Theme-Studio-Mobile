# PS4 Theme Studio Mobile 0.2.6 — Corrección de vista XMB

## Correcciones
- `Function Preview` es ahora la vista inicial del editor, por lo que el usuario ve inmediatamente la fila de funciones que se está editando.
- Se conserva el orden de la referencia PS4: **PlayStation Store → Notificaciones → Amigos → Mensajes → Party → Perfil → Trofeos → Ajustes → Alimentación**.
- La fila se coloca en la zona media-baja del fondo, no pegada al borde inferior.
- Se amplían los iconos y el espacio vertical de la fila; Ajustes aparece seleccionado y ampliado, con su etiqueta debajo.
- Se corrige la carga de recursos originales: el decodificador normaliza rutas con o sin `original_creator/`, evitando rutas duplicadas o incompletas.
- Se mantienen las claves internas de iconos de 0.2.5 para no perder compatibilidad con proyectos ya creados.
- Se conserva la redimensión y verificación física de PNG introducida en 0.2.4.

## Alcance
Esta entrega es código fuente. No se ha generado ni probado un APK en este entorno; la compilación e inspección visual final deben hacerse en Code on the Go.
