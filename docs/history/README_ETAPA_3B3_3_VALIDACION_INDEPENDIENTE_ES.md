# Etapa 3B.3.3 — validación independiente de bytes del PFS externo

## Objetivo

Esta subetapa corrige el plan físico de las etapas 3B.3.1 y 3B.3.2 y añade un segundo lector que inspecciona la imagen serializada byte por byte. La comparación se hizo contra el comportamiento de `PfsBuilder`, `PfsHeader`, `DinodeS32`, `FSNode.FullPath()`, `FlatPathTable` y `PFSCWriter` de [OpenOrbis/LibOrbisPkg](https://github.com/OpenOrbis/LibOrbisPkg), además de la descripción del formato PFS de [PS4 Developer Wiki](https://www.psdevwiki.com/ps4/PFS).

**Corrección importante:** los autotests anteriores verificaban que nuestro planificador y nuestro ensamblador coincidieran entre sí. No eran una validación independiente del formato. Al comparar con el código de LibOrbisPkg encontramos cuatro diferencias y las corregimos aquí; por eso quedan marcados como históricos los documentos de 3B.3.1 y 3B.3.2.

## Cambios corregidos

1. **Un solo bloque vacío después del FPT.** El bloque 4 es el bloque vacío que LibOrbisPkg también excluye del recorrido AES-XTS. No hay un segundo bloque de relleno independiente.
2. **Hash FPT correcto.** LibOrbisPkg construye el FPT antes de insertar `uroot` en la lista de nodos. Para el archivo hijo de la raíz, `FullPath()` produce `"/pfs_image.dat"`; el hash ASCII en mayúsculas es `0x7A61BFD3`. No es el hash de `"uroot/pfs_image.dat"`.
3. **Campos del encabezado diferenciados.** `NBlock` conserva su valor `1`; el total de bloques se guarda en `Ndblock`.
4. **Tamaño comprimido del archivo PFSC.** El inode de `pfs_image.dat` registra el tamaño total del archivo PFSC en `Size`, pero en `SizeCompressed` registra el tamaño de la imagen PFS interna, excluyendo los 65,536 bytes de cabecera PFSC.

## Layout corregido

Para el ejemplo de referencia:

- PFS interno: `6,881,280` bytes.
- Cabecera PFSC: `65,536` bytes.
- PFSC completo: `6,946,816` bytes, 106 bloques de 64 KiB.
- Inodos: 4 (`super-root` 0, FPT 1, `uroot` 2, `pfs_image.dat` 3).
- Bloques externos: 113.
- Tamaño externo: `7,405,568` bytes.

| Bloque | Contenido |
|---:|---|
| 0 | Cabecera PFS |
| 1 | Tabla de inodos (`DinodeS32`) |
| 2 | Dirents de `super-root` |
| 3 | `flat_path_table` |
| 4 | Bloque vacío reservado y excluido de XTS |
| 5 | Bloque indirecto, cuando el PFSC excede 12 bloques |
| 6 | Dirents de `uroot`, cuando hay bloque indirecto |
| 7–112 | Los 106 bloques del PFSC de referencia |

El bloque indirecto aparece antes del directorio `uroot` porque así lo asigna el planificador de bloques de LibOrbisPkg para este archivo. Para un payload de hasta 12 bloques no se reserva el bloque indirecto: `uroot` queda en el bloque 5 y el payload comienza en el 6.

## Archivos incluidos

- `app/src/main/cpp/pkg_engine/pfs_external_layout.h/.cpp`: layout físico corregido.
- `app/src/main/cpp/pkg_engine/pfs_external_validate.h/.cpp`: validador independiente que analiza bytes crudos sin invocar `PfsHeader`, `DinodeS32`, `PfsExternalLayout` ni sus serializadores.
- `tests/pfs_external_layout_selftest.cpp`: prueba del layout corregido.
- `tests/pfs_external_image_selftest.cpp`: prueba del ensamblador actualizada.
- `tests/pfs_external_validate_selftest.cpp`: prueba del nuevo validador y mutaciones deliberadas.

El validador revisa encabezado, contadores, tabla de inodos, offsets de referencias, dirents, hash FPT, bloque reservado, referencias indirectas, tamaños PFSC y copia exacta del payload. También comprueba que las firmas sigan vacías en esta imagen intermedia.

## Compilación y prueba en Android ARM64

Ejecuta desde la raíz del proyecto. Si `ANDROID_HOME` no está definido en tu terminal, usa esta ruta explícita:

```bash
export ANDROID_HOME="/data/data/com.itsaky.androidide/files/home/android-sdk"
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export ANDROID_NDK_HOME="$NDK"
export NDK_HOME="$NDK"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
```

### 1. Planificador

```bash
"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pfs_external_structs.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_layout.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_image.cpp \
  tests/pfs_external_layout_selftest.cpp \
  -lc++_shared -o pfs_layout_stage3b3_3_test
```

### 2. Ensamblador

```bash
"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pfs_external_structs.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_layout.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_image.cpp \
  tests/pfs_external_image_selftest.cpp \
  -lc++_shared -o pfs_image_stage3b3_3_test
```

### 3. Validador independiente

```bash
"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pfs_external_structs.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_layout.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_image.cpp \
  app/src/main/cpp/pkg_engine/pfs_external_validate.cpp \
  tests/pfs_external_validate_selftest.cpp \
  -lc++_shared -o pfs_validate_stage3b3_3_test
```

### Ejecutar los tres binarios

El almacenamiento compartido de Android puede estar montado como `noexec`; por eso se copian al almacenamiento privado de la terminal:

```bash
mkdir -p "$HOME/stage3b3_3_test"
cp pfs_layout_stage3b3_3_test pfs_image_stage3b3_3_test pfs_validate_stage3b3_3_test "$HOME/stage3b3_3_test/"
chmod 700 "$HOME/stage3b3_3_test/"*_stage3b3_3_test
"$HOME/stage3b3_3_test/pfs_layout_stage3b3_3_test"
"$HOME/stage3b3_3_test/pfs_image_stage3b3_3_test"
"$HOME/stage3b3_3_test/pfs_validate_stage3b3_3_test"
```

## Límites: qué demuestra y qué no

- Demuestra coherencia del layout corregido con el comportamiento observado en el código fuente de LibOrbisPkg y que un segundo parser de bytes crudos puede leer el resultado y rechazar las cuatro regresiones.
- No equivale a ejecutar `LibOrbisPkg` sobre la imagen. Todavía no se ha ejecutado `pfs_extract` ni otra herramienta externa que abra esta salida.
- No calcula HMAC-SHA-256 para firmas PFS ni cifra sectores con AES-XTS. Los campos de firma permanecen a cero; los flags reflejan el modo previsto del PFS externo final.
- No genera un PKG final ni demuestra instalación en PS4.
- No integrar todavía en `pkg_engine_core.cpp` ni modificar JNI/Gradle. El conversor de audio queda intacto.

**No instales ni copies a la PS4 la imagen producida por esta etapa.** Es solo un artefacto intermedio para validación. La siguiente etapa tendrá que implementar el firmado, el cifrado y la validación cruzada con una herramienta externa antes de generar un PKG de prueba.
