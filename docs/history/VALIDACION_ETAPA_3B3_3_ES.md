# Informe de validación — Etapa 3B.3.3

## Resultado

La corrección del layout y el ensamblador, junto con el validador independiente de bytes crudos, compiló y pasó sus autotests en el entorno host con GCC y Clang usando `-std=c++17 -O2 -Wall -Wextra -Werror`.

También se recompilaron y ejecutaron las regresiones anteriores de criptografía, estructuras PFS y árbol de inodos: todas pasaron.

## Comparación del formato y correcciones

La revisión del código de [OpenOrbis/LibOrbisPkg](https://github.com/OpenOrbis/LibOrbisPkg) mostró diferencias que los autotests de coherencia interna no podían descubrir. Se corrigieron:

- Reserva del espacio: el bloque 4 es el único bloque vacío después del FPT y también el bloque omitido por el recorrido XTS.
- FPT: la ruta que se hashea es `/pfs_image.dat`, con hash `0x7A61BFD3`.
- Cabecera: `NBlock = 1`; el total se guarda en `Ndblock`.
- Inode PFSC: `Size` contiene el tamaño completo PFSC; `SizeCompressed` contiene el tamaño del PFS interno sin la cabecera PFSC.

Los antiguos valores `0xB71C7A4A`, 114 bloques y 7,471,104 bytes quedan obsoletos.

## Resultados de GCC y Clang

### Planificador físico

```text
OK: outer PFS block layout, inode ordering, FPT hash/value, super-root and uroot dirents, serialized inode and header fields, reserved blocks, direct and single-indirect payload allocation, Metal Sonic-sized PFSC planning, overflow guards
SMALL_TOTAL_BLOCKS=8 INDIRECT_13_TOTAL_BLOCKS=20 METAL_SONIC_INNER_PFS_BYTES=6881280 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_PFSC_BLOCKS=106 METAL_SONIC_OUTER_BLOCKS=113
```

### Ensamblador binario

```text
OK: outer PFS image assembly, superblock, inode table, super-root, FPT, reserved blocks, uroot, PFSC payload scatter-copy, zero padding, single-indirect block, Metal Sonic-sized image and mismatch guards
SMALL_IMAGE_BYTES=524288 INDIRECT_13_IMAGE_BYTES=1310720 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_OUTER_BLOCKS=113 METAL_SONIC_OUTER_BYTES=7405568
```

### Validador de bytes independiente

```text
OK: independent raw-byte PFS validation against LibOrbisPkg layout, header fields, inode metadata, FPT path hash, directory entries, reserved block, indirect pointers, PFSC sizes and byte-for-byte payload
DIRECT_ONLY_BLOCKS=8 INDIRECT_13_BLOCKS=20 METAL_PFSC_BLOCKS=106 METAL_INDIRECT_ENTRIES=94 METAL_OUTER_BLOCKS=113 METAL_OUTER_BYTES=7405568
OK: validator rejected nblock, FPT hash, compressed-size and indirect-pointer regressions
```

GCC y Clang produjeron las mismas líneas de salida.

## Regresiones previas

También pasaron:

- Criptografía: SHA-256, HMAC-SHA256, vector NIST AES-128, roundtrip AES-XTS y derivación de claves PS4.
- Estructuras: tamaños DinodeS32/DinodeS64, offsets del superbloque, tabla de referencias y dirents.
- Árbol: jerarquía exterior `/uroot/pfs_image.dat`, enlaces de inodos, orden de hijos, rutas planas y colisiones.

## Resultado del caso de referencia Metal Sonic

| Elemento | Tamaño |
|---|---:|
| PFS interno | 6,881,280 bytes |
| Cabecera PFSC | 65,536 bytes |
| PFSC completo | 6,946,816 bytes |
| Bloques PFSC | 106 |
| Bloques externos | 113 |
| Imagen PFS externa | 7,405,568 bytes |
| Entradas indirectas | 94 |

Distribución para el caso de 106 bloques PFSC: bloque 0 cabecera, bloque 1 tabla de inodos, bloque 2 super-root, bloque 3 FPT, bloque 4 vacío, bloque 5 indirecto, bloque 6 `uroot`, bloques 7–112 payload PFSC.

## Límites que permanecen

Esta etapa no prueba que LibOrbisPkg haya abierto realmente la imagen: no ejecutamos su herramienta sobre nuestro archivo. La comparación se hizo contra el código fuente y el parser independiente fue desarrollado para leer offsets crudos. Esta etapa tampoco escribe HMAC, no aplica AES-XTS, no genera un PKG completo y no se ha probado en PS4. Por tanto, **la imagen sigue siendo intermedia y no debe instalarse**.

La siguiente etapa debe implementar el firmado y el cifrado respetando el orden de LibOrbisPkg y luego validar la salida con una herramienta externa antes de generar un PKG de prueba.
