# Validación de Etapa 3B.3.5

Se añadió un escritor secuencial que mantiene un solo bloque de trabajo de 65,536 bytes. La prueba compara byte por byte el archivo emitido con `build_outer_pfs_image()` para:
- PFSC de 2 bloques (solo referencias directas).
- PFSC de 14 bloques (12 directos + 2 referencias indirectas).\n- PFSC de 106 bloques, equivalente al tamaño del payload de Metal Sonic usado en las etapas previas.

También comprueba tamaño exacto y rechazo de layout inconsistente.

Esta etapa no implementa HMAC/AES-XTS y no produce un PFS instalable. El payload PFSC de entrada aún reside completo en memoria; la reducción es evitar una segunda asignación del tamaño de la imagen externa.
