# Changelog — Etapa 4.2Q.11

- Añadido `build_finalize_verify_real_theme_project_pkg()` para integrar proyectos estáticos reales.
- Añadido preflight y carga segura de PARAM.SFO, ICON0, PIC1 y outer PFS.
- Añadida comprobación estricta de tamaños contra el perfil metadata system-theme de 12 entradas.
- Añadida extracción automática de `DigestInputs` y `MajorParam` desde el SFO real.
- Integrado el pipeline Q9/Q10 de entradas especiales, cifrado, digests, cabecera y verificación independiente.
- Añadida comparación byte por byte del PFS incorporado en el PKG final.
- Añadido runner de integración que guarda el candidato generado.
- No se modificó el conversor de audio.
