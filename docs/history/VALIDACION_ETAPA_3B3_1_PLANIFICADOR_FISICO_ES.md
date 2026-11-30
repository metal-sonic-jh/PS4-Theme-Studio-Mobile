> **AVISO: DOCUMENTO HISTÓRICO SUPERADO.** La Etapa 3B.3.3 comparó el planificador inicial con el código de LibOrbisPkg y corrigió cuatro detalles del formato. Los valores de esta versión anterior (hash FPT `0xB71C7A4A`, 114 bloques externos, 7,471,104 bytes y desplazamientos posteriores) ya no deben usarse. La referencia vigente es `README_ETAPA_3B3_3_VALIDACION_INDEPENDIENTE_ES.md` y `VALIDACION_ETAPA_3B3_3_ES.md`.

---

# Validación — Etapa 3B.3.1

## Resultado

El nuevo planificador compiló y pasó el autotest local con GCC y Clang usando:

`-std=c++17 -O2 -Wall -Wextra -Werror`

## Casos validados

1. PFSC diminuto: 1 bloque de datos, layout externo total de 8 bloques.
2. PFSC de 13 bloques: usa un bloque indirecto, empieza `uroot` en bloque 7 y payload en bloque 8; total 21 bloques.
3. Referencia Metal Sonic: PFS interno de 6,881,280 bytes; PFSC añade su cabecera de 65,536 bytes, por lo que `pfs_image.dat` ocupa 6,946,816 bytes. Eso requiere 106 bloques de payload y 114 bloques externos totales.
4. FPT: hash ASCII mayúscula de `uroot/pfs_image.dat` = `0xB71C7A4A`, mapeado al inodo 3.
5. Dirents de super-root: 56 bytes; dirents de uroot: 80 bytes.
6. Rechazo del PFSC vacío y de tamaños que requieren doble indirección, que aún no está implementada.

## Salidas exactas

```text
OK: outer PFS block layout, inode ordering, FPT hash/value, super-root and uroot dirents, reserved blocks, direct and single-indirect payload allocation, Metal Sonic-sized PFSC planning, overflow guards
SMALL_TOTAL_BLOCKS=8 INDIRECT_13_TOTAL_BLOCKS=21 METAL_SONIC_INNER_PFS_BYTES=6881280 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_PFSC_BLOCKS=106 METAL_SONIC_OUTER_BLOCKS=114
```

## Lo que falta

Esta validación es del planificador, no de una imagen PFS serializada. La siguiente subetapa debe escribir inodos, superbloque, FPT, directorios, bloque indirecto y datos PFSC con el layout calculado. Después se calcularán las firmas HMAC y se aplicará AES-XTS en ese orden.
