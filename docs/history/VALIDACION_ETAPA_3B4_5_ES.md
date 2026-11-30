# Validación — Etapa 3B.4.5

## Resultado local

Compilación y ejecución aprobadas con GCC y Clang en entorno host, C++17, `-Wall -Wextra -Werror`.

Salida:

```
OK: Metal Sonic-sized PFSC streaming, independent raw-byte validation of signed PFS, 94 indirect references, dependency-ordered HMAC, AES-XTS encryption, plaintext header preservation, reserved empty-block exclusion, atomic publication and invalid-input destination preservation
PFSC_BYTES=6946816 INNER_PFS_BYTES=6881280 INDIRECT_ENTRIES=94 OUTER_BYTES=7405568 EMPTY_BLOCK=4 HMAC=yes AES_XTS=yes
```

## Alcance

- Se validó el layout en bytes crudos antes de insertar firmas HMAC.
- Se verificó la presencia de 94 referencias indirectas.
- Se verificó el pipeline HMAC seguido de AES-XTS.
- Se verificó que la cabecera de 64 KiB y el bloque reservado permanezcan sin cifrar.
- Se verificó el rechazo de entrada de tamaño inválido y la preservación del destino previo.

**Pendiente:** ejecutar la misma prueba en Android ARM64. Esta validación no equivale a probar un PKG en PS4 ni certifica compatibilidad final.
