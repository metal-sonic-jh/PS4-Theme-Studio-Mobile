# Cambios — Etapa 3B.5

- ABI del motor nativo incrementado de 3 a 4.
- Añadida la operación `build_theme_outer_pfs()` en el motor central.
- Conectada la creación del PFS interno, wrapper PFSC, EKPFS derivada del Content ID y passcode GP4, firma HMAC-SHA256 y cifrado AES-XTS-128.
- Expuesta la operación por JNI y `NativePkgEngine.buildOuterPfs()`.
- Añadida la acción **Construir PFS externo (prueba)** en la pantalla del proyecto.
- Añadido un self-test de extremo a extremo para proyecto → PFS interno → PFSC → PFS externo.
- No se implementó el contenedor PKG completo ni se afirmó compatibilidad de instalación en PS4.
- No se modificaron los archivos del convertidor de audio.
