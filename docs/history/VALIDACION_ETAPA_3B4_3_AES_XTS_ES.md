# Validación — Etapa 3B.4.3 AES-XTS

## Pruebas incluidas

- Escritura transaccional a archivo temporal y sustitución final del original.
- Búfer de copia limitado a 64 KiB y búfer XTS fijo de 4 KiB.
- Reutilización de las claves XTS derivadas desde EKPFS y seed del header.
- Recorrido XTS proveniente del plan existente: sector inicial 16; exclusión del bloque 4.
- Verificación por descifrado de cada sector cifrado y comparación exacta con la imagen firmada previa.
- Comprobación byte a byte de que ninguna zona no incluida en el plan cambia.
- Rechazo de archivo de tamaño incorrecto y conservación del archivo original.

## Resultado esperado en Android

```text
OK: transactional file-backed AES-XTS-128 encryption, 4 KiB sectors, little-endian sector tweaks, start at sector 16, reserved block exclusion, exact decrypt roundtrip and invalid-size destination preservation
XTS_SECTORS=96 SECTOR_SIZE=4096 HEADER_PLAINTEXT_BYTES=65536 EMPTY_BLOCK=4 WORKING_SECTOR_BYTES=4096
```

La prueba de Android ARM64 queda pendiente hasta que se ejecute en el teléfono. La prueba local solo valida que el código compile y pase sus autotests en el entorno local.
