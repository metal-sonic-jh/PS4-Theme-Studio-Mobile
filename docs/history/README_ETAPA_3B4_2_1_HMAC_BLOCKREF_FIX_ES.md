# Corrección Etapa 3B.4.2.1 — Referencias HMAC completas

Esta corrección debe aplicarse sobre la base que ya contiene la Etapa 3B.4.2.

## Qué se corrigió

La revisión directa de `PFSBuilder.cs` de OpenOrbis/LibOrbisPkg mostró que cada referencia firmada ocupa **36 bytes**:
- 32 bytes: HMAC-SHA256.
- 4 bytes: número de bloque en little-endian.

La implementación anterior escribía el HMAC de 32 bytes, pero no escribía el número de bloque. La prueba anterior tampoco comprobaba esos cuatro bytes. Además, para volver a firmar correctamente el encabezado, se deben poner a cero los 36 bytes de su propia referencia dentro del rango autenticado.

Esta corrección:
- escribe el digest HMAC y `job.block_index` en little-endian;
- valida los cuatro bytes del número de bloque en el self-test;
- pone a cero la referencia completa de 36 bytes del HMAC del encabezado;
- conserva el flujo transaccional e idempotente.

## Archivos incluidos

- `app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp`
- `tests/pfs_external_hmac_selftest.cpp`

No modifica el conversor de audio, JNI, Gradle ni los módulos de interfaz.

## Compilación host de referencia

Desde la raíz del proyecto:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iapp/src/main/cpp/pkg_engine app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp tests/pfs_external_hmac_selftest.cpp -o pfs_hmac_stage3b4_2_1_test
./pfs_hmac_stage3b4_2_1_test
```

## Resultado esperado

```text
OK: transactional and idempotent PFS HMAC-SHA256 signing, 36-byte signed block references, little-endian block numbers, dependency-ordered metadata signatures, full header self-slot zeroing, exact signature verification and invalid-size destination preservation
DATA_SIGNATURES=3 FINAL_SIGNATURES=4 TOTAL_SIGNATURES=7 BLOCK_SIZE=65536
```

El test host ya pasó. Falta compilar y ejecutar esta corrección en Android ARM64 antes de declarar cerrada esta subetapa.
