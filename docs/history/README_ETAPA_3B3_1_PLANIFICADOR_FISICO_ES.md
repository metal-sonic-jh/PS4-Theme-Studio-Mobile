> **AVISO: DOCUMENTO HISTÓRICO SUPERADO.** La Etapa 3B.3.3 comparó el planificador inicial con el código de LibOrbisPkg y corrigió cuatro detalles del formato. Los valores de esta versión anterior (hash FPT `0xB71C7A4A`, 114 bloques externos, 7,471,104 bytes y desplazamientos posteriores) ya no deben usarse. La referencia vigente es `README_ETAPA_3B3_3_VALIDACION_INDEPENDIENTE_ES.md` y `VALIDACION_ETAPA_3B3_3_ES.md`.

---

# Etapa 3B.3.1 — Planificador físico del PFS externo

Este parche añade un planificador independiente para el PFS externo de PS4. No modifica `pkg_engine_core.cpp`, JNI, Gradle ni el motor de audio.

## Archivos nuevos

- `app/src/main/cpp/pkg_engine/pfs_external_layout.h`
- `app/src/main/cpp/pkg_engine/pfs_external_layout.cpp`
- `tests/pfs_external_layout_selftest.cpp`

## Qué calcula

- Bloques de 64 KiB y tamaño total final del filesystem.
- Bloque de cabecera, tabla de inodos, superbloque raíz y `uroot`.
- `flat_path_table` de la estructura externa fija `uroot/pfs_image.dat`.
- Bloques de reserva posteriores al FPT, incluido el bloque especial omitido por el recorrido XTS.
- Bloques de datos del PFSC y el puntero de bloque indirecto cuando el archivo excede los 12 punteros directos.
- Inodos numerados como LibOrbisPkg: super-root 0, FPT 1, uroot 2, pfs_image.dat 3.
- Dirents de super-root y uroot.
- Cabecera PFS con los contadores y referencias a los bloques de inodos.

## Límites explícitos de esta subetapa

- No escribe todavía el archivo PFS externo.
- Los campos de firma dentro de las referencias a bloques siguen en cero.
- No ejecuta HMAC ni AES-XTS.
- Soporta hasta 12 bloques directos más 1820 entradas de un bloque indirecto (1832 bloques de datos del PFSC). Los bloques doblemente indirectos quedan para una ampliación posterior; si se excede el límite, se devuelve un error claro en vez de truncar los punteros.
- La prueba usa tamaños simulados; todavía no valida el PFS con LibOrbisPkg ni en una PS4.

## Compilación ARM64 desde la raíz del proyecto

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
  app/src/main/cpp/pkg_engine/pfs_external_layout.cpp \
  tests/pfs_external_layout_selftest.cpp \
  -lc++_shared \
  -o pfs_layout_stage3b3_1_test
```

## Ejecución en Android

El almacenamiento compartido de Android suele estar montado con `noexec`; por eso copia el binario a `$HOME`:

```bash
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p "$HOME/stage3b3_1_test"
cp pfs_layout_stage3b3_1_test "$HOME/stage3b3_1_test/"
chmod 700 "$HOME/stage3b3_1_test/pfs_layout_stage3b3_1_test"
"$HOME/stage3b3_1_test/pfs_layout_stage3b3_1_test"
```

## Salida esperada

```text
OK: outer PFS block layout, inode ordering, FPT hash/value, super-root and uroot dirents, reserved blocks, direct and single-indirect payload allocation, Metal Sonic-sized PFSC planning, overflow guards
SMALL_TOTAL_BLOCKS=8 INDIRECT_13_TOTAL_BLOCKS=21 METAL_SONIC_INNER_PFS_BYTES=6881280 METAL_SONIC_PFSC_BYTES=6946816 METAL_SONIC_PFSC_BLOCKS=106 METAL_SONIC_OUTER_BLOCKS=114
```

No hace falta compilar ni instalar una APK para esta prueba.
