> **AVISO: DOCUMENTO HISTÓRICO SUPERADO.** La Etapa 3B.3.3 corrigió el layout después de compararlo con LibOrbisPkg. Los resultados de 114 bloques / 7,471,104 bytes de este informe son incorrectos para el PFSC de referencia. Usa la documentación de Etapa 3B.3.3: 113 bloques / 7,405,568 bytes.

---

# Etapa 3B.3.2 — ensamblador binario del PFS externo

## Qué añade
Archivos nuevos:
- `app/src/main/cpp/pkg_engine/pfs_external_image.h`
- `app/src/main/cpp/pkg_engine/pfs_external_image.cpp`
- `tests/pfs_external_image_selftest.cpp`

No reemplaza archivos existentes y no modifica JNI, Gradle, `pkg_engine_core`, ni el convertidor de audio.

## Función
`build_outer_pfs_image(layout, pfsc_payload)` crea una imagen PFS externa en memoria usando el plan producido por `calculate_outer_pfs_layout()` y el contenido completo del archivo PFSC.

Escribe:
1. Bloque 0: superbloque.
2. Tabla de inodos: registros `DinodeS32`.
3. Bloque super-root y sus dirents.
4. FPT.
5. Bloques reservados en cero.
6. Bloque de referencias indirectas (cuando se requieren).
7. Directorio `uroot`.
8. Bytes PFSC en los bloques físicos asignados, con padding cero al final.

Las firmas de las referencias y del bloque indirecto permanecen en cero. No aplica HMAC ni AES-XTS. Por tanto, esta salida es una **imagen intermedia de desarrollo**, no un PFS final instalable ni una imagen que deba probarse en la PS4.

## Importante: entrada requerida
`pfsc_payload` debe contener el archivo PFSC completo (cabecera PFSC + PFS interno), no solamente el PFS interno.

Para el caso de referencia:
- PFS interno: 6,881,280 bytes
- cabecera PFSC: 65,536 bytes
- PFSC completo: 6,946,816 bytes
- bloques PFSC: 106
- PFS externo planificado: 114 bloques = 7,471,104 bytes

## Prueba local
La prueba automática se ejecutó con GCC y Clang:
```text
OK: outer PFS image assembly, superblock, inode table, super-root, FPT, reserved blocks, uroot, PFSC payload scatter-copy, zero padding, single-indirect block, Metal Sonic-sized image and mismatch guards
SMALL_IMAGE_BYTES=524288 INDIRECT_13_IMAGE_BYTES=1376256 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_OUTER_BLOCKS=114 METAL_SONIC_OUTER_BYTES=7471104
```

## Prueba Android ARM64
Desde la raíz del proyecto:
```bash
"$NDK/bin/clang++" \\
  --target=aarch64-unknown-linux-android24 \\
  --sysroot="$SYS" \\
  -B"$SYS/usr/lib/" \\
  -L"$SYS/usr/lib/" \\
  -Iapp/src/main/cpp/pkg_engine \\
  -std=c++17 -O2 -Wall -Wextra -Werror \\
  -fexceptions -frtti \\
  app/src/main/cpp/pkg_engine/pfs_external_structs.cpp \\
  app/src/main/cpp/pkg_engine/pfs_external_layout.cpp \\
  app/src/main/cpp/pkg_engine/pfs_external_image.cpp \\
  tests/pfs_external_image_selftest.cpp \\
  -lc++_shared \\
  -o pfs_image_stage3b3_2_test
```

Copiar al almacenamiento privado de Termux y ejecutar:
```bash
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p "$HOME/stage3b3_2_test"
cp pfs_image_stage3b3_2_test "$HOME/stage3b3_2_test/"
chmod 700 "$HOME/stage3b3_2_test/pfs_image_stage3b3_2_test"
"$HOME/stage3b3_2_test/pfs_image_stage3b3_2_test"
```

Salida esperada:
```text
OK: outer PFS image assembly, superblock, inode table, super-root, FPT, reserved blocks, uroot, PFSC payload scatter-copy, zero padding, single-indirect block, Metal Sonic-sized image and mismatch guards
SMALL_IMAGE_BYTES=524288 INDIRECT_13_IMAGE_BYTES=1376256 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_OUTER_BLOCKS=114 METAL_SONIC_OUTER_BYTES=7471104
```

No se requiere compilar ni instalar APK. No integres este módulo todavía en `pkg_engine_core.cpp`. La siguiente subetapa será generar la imagen desde un PFSC real y contrastar offsets y contenido con LibOrbisPkg; después se incorporarán firmas y cifrado.
