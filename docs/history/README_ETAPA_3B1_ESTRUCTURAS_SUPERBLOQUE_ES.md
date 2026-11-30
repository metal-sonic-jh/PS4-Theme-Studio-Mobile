# PS4 Theme Studio Mobile — Etapa 3B.1
## Estructuras binarias y superbloque del PFS externo

Esta entrega implementa la primera parte del constructor del PFS externo: serializadores binarios independientes para el superbloque, el inodo firmado de 64 bits usado en la cabecera, los inodos ordinarios firmados de 32 bits y las entradas de directorio.

**No modifica** `pkg_engine_core.cpp`, JNI, Java/Kotlin, Gradle ni el motor de audio. Tampoco crea todavía el PFS externo completo, ni firma/cifra sus bloques. Es una etapa aislada para validar que las estructuras binarias tengan los tamaños y offsets correctos antes de construir el árbol de archivos.

## Archivos del parche

Copiar desde la raíz del ZIP, conservando las rutas:

- `app/src/main/cpp/pkg_engine/pfs_external_structs.h`
- `app/src/main/cpp/pkg_engine/pfs_external_structs.cpp`
- `tests/pfs_external_structs_selftest.cpp`

No reemplazar archivos existentes: son módulos nuevos.

## Qué implementa

- `serialize_pfs_header_block`: bloque de cabecera de 64 KiB, versión 1, magic `20130315`, flags y campos little-endian, inodo de firma de cabecera, `UnknownIndex` y seed.
- `serialize_dinode_s64`: entrada de firma de inodo de 64 bits usada dentro de la cabecera. Tamaño exacto `0x310` (784 bytes).
- `serialize_dinode_s32`: inodo ordinario firmado que usa `PfsBuilder` cuando `Sign=true`. Tamaño exacto `0x2C8` (712 bytes).
- `serialize_dirent` y `calculate_dirent_size`: entradas de directorio alineadas a 8 bytes, siguiendo `PfsDirent.CalculateEntSize()`.

Los offsets comprobados incluyen:

- Cabecera: `version=0x00`, `magic=0x08`, `block_size=0x20`, `nblock=0x28`.
- Inodo de firma de cabecera: `0x50`.
- `UnknownIndex`: `0x36C`.
- Seed de 16 bytes: `0x370`.
- Área de firma de cabecera reservada para una etapa posterior: `0x380`.

El módulo serializa bytes expresamente y no usa `#pragma pack` ni depende de la alineación ABI.

## Compilación y prueba en Android ARM64

Ejecutar desde la carpeta raíz del proyecto en COTG/Termux. Se presupone que `$NDK` y `$SYS` ya están definidos como en la prueba de Etapa 3A.

```bash
"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pfs_external_structs.cpp \
  tests/pfs_external_structs_selftest.cpp \
  -lc++_shared \
  -o pfs_structs_stage3b1_test
```

Si compila, Android puede impedir la ejecución desde `Download` por la opción `noexec`. Como hicimos en Etapa 3A, copiar el binario al directorio privado:

```bash
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p "$HOME/stage3b1_test"
cp pfs_structs_stage3b1_test "$HOME/stage3b1_test/"
chmod 700 "$HOME/stage3b1_test/pfs_structs_stage3b1_test"
"$HOME/stage3b1_test/pfs_structs_stage3b1_test"
```

Salida esperada:

```text
OK: DinodeS32 size, DinodeS64 layout, PFS superblock offsets, seed/index offsets, dirent layout, ASCII validation
PFS_HEADER_BLOCK_SIZE=65536
DINODE_S32_SIZE=712 DINODE_S64_SIZE=784 UROOT_DIRENT_SIZE=24
```

## Límites conocidos

- Los nombres de `PfsDirent` se restringen a componentes ASCII de un solo nivel. Se rechazan bytes no ASCII, separadores y nombres vacíos para evitar escribir rutas ambiguas o longitudes que no coincidan con la codificación usada en este primer port.
- La cabecera crea un bloque de 64 KiB y deja intacta/reservada el área de firma a partir de `0x380`; el cálculo y la escritura de HMAC corresponden a una etapa posterior.
- Todavía no se construyen `uroot`, `flat_path_table`, `collision_resolver`, inodos completos del árbol ni bloques de datos.
- Todavía no se aplican HMAC ni AES-XTS.

## Siguiente paso

Después de que el autotest pase en el teléfono, Etapa 3B.2 añadirá la representación de nodos, entradas de directorio, inodos y `flat_path_table`. Luego se hará la asignación de bloques y se escribirá un PFS externo **sin cifrar**, que pueda inspeccionarse antes de activar firmas y AES-XTS.

## Referencia técnica

Los formatos se contrastaron con LibOrbisPkg 0.5, especialmente `LibOrbisPkg/PFS/PfsStructs.cs`, `FlatPathTable.cs`, `PfsProperties.cs` y `PFSBuilder.cs`. Esta entrega es un port C++ independiente de las estructuras binarias necesarias para la compatibilidad; no incorpora archivos fuente C# de LibOrbisPkg.
