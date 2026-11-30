# Validación — Etapa 3B.3.6

## Implementación

Se añadió `write_outer_pfs_image_file_streaming_from_file()`, que consume el PFSC desde una ruta de archivo y escribe la imagen PFS externa en bloques de 65,536 bytes. El PFSC de origen no se materializa en un vector completo.

## Pruebas locales ejecutadas

Compilado con ambos compiladores usando C++17, optimización `-O2` y `-Wall -Wextra -Werror`:

- GCC: **PASS**.
- Clang: **PASS**.

Salida de ambas pruebas:

```text
OK: file-backed PFSC streaming, bounded 64 KiB working block, byte-for-byte match with in-memory assembler, direct and single-indirect payloads, exact source-size checks, same-file rejection and destination preservation
BLOCK_SIZE=65536 SMALL_PFSC_BYTES=131072 INDIRECT_PFSC_BYTES=917504 INDIRECT_ENTRIES=2 METAL_PFSC_BLOCKS=106 WORKING_BUFFER_BYTES=65536
```

## Casos cubiertos

| Caso | Resultado local |
|---|---|
| PFSC de 2 bloques | PASS |
| PFSC de 14 bloques y datos indirectos | PASS |
| PFSC de 106 bloques (tamaño de referencia Metal Sonic) | PASS |
| Coincidencia byte por byte con ensamblador en memoria | PASS |
| Reemplazo de destino existente después de completar el temporal | PASS |
| PFSC más corto que el tamaño declarado | PASS (rechazo esperado) |
| Origen y destino iguales | PASS (rechazo esperado) |
| Archivo PFSC inexistente | PASS (rechazo esperado) |
| Preservación del destino ante fallos | PASS |

## Regresión de etapas anteriores

Se volvieron a compilar y ejecutar localmente las pruebas de:

- planificador físico (3B.3.1),
- ensamblador binario (3B.3.2),
- validador de bytes (3B.3.3),
- escritura a archivo desde memoria (3B.3.4),
- escritura por bloques desde vector (3B.3.5).

Todas pasaron.

## Pendiente

La validación ARM64 en el teléfono queda pendiente. Tampoco se ha comprobado todavía este archivo con el ejecutable externo de LibOrbisPkg, ni se han aplicado HMAC o AES-XTS. Por tanto, este resultado no certifica un PFS final instalable en PS4.
