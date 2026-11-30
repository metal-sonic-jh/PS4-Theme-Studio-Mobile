# Changelog — Etapa 3B.5.1

- Rechazo explícito de enlaces simbólicos en proyectos de tema.
- Eliminado el recorrido `skip_permission_denied` que podía ocultar carpetas inaccesibles.
- Verificación de fin de archivo después de copiar cada recurso para detectar cambios concurrentes de tamaño.
- Self-test reforzado con contenido binario `.at9`, XML y PNG comprobado dentro del PFS interno.
- Sin cambios en `libthemeaudio.so`, conversor KVAG/IMA SSI ni importación AT9.
