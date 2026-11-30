# Etapa 4.2A — PKG Entry Writer (diseño y tabla de metadatos)

## Objetivo

Añadir el primer escritor nativo de estructura PKG para temas estáticos de PS4. El módulo planifica las entradas del cuerpo, calcula offsets y tamaños, crea la tabla de nombres, serializa la tabla de metadatos de 0x20 bytes por entrada y prepara el prefijo estructural de la cabecera.

## Archivos añadidos

- `app/src/main/cpp/pkg_engine/pkg_container_writer.h`
- `app/src/main/cpp/pkg_engine/pkg_container_writer.cpp`
- `tests/pkg_container_writer_selftest.cpp`

No reemplaza ni modifica `pkg_container_format.*` de la Etapa 4.1. Tampoco modifica el conversor de audio, `MainActivity.kt`, JNI ni las bibliotecas actuales. El módulo queda independiente para validarlo antes de integrarlo.

## Diseño confirmado contra el PKG de referencia

La prueba `Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg` confirma este perfil:

- Magic `7F 43 4E 54` (`\x7FCNT`).
- `entry_count=12`, `sc_entry_count=6`, `entry_count_2=12`.
- Tabla METAS en `0x2A80`; cada registro ocupa `0x20` bytes, con seis campos big-endian de 32 bits y ocho bytes reservados a cero.
- Inicio del cuerpo `0x2000`.
- Datos de entradas alineados a `0x10` bytes.
- Cuerpo redondeado a `0x80000` bytes; por eso PFS externo inicia en `0x180000`.
- Tipo de contenido AC `0x1B`, DRM PS4 `0x0F`, `IRO_TAG=2`.
- Tamaño PFS `0x710000`; tamaño total del PKG `0x890000`.

La tabla se serializa ordenada por ID; los offsets físicos siguen el orden de escritura solicitado. La tabla de nombres es independiente y sus offsets se guardan en cada registro METAS.

## Qué hace esta subetapa

`build_theme_pkg_layout()` valida los campos base del tema, requiere las 12 entradas estructurales del perfil de referencia, asigna offsets, calcula el tamaño de DIGESTS/METAS/nombres y devuelve:

- `records`: registros METAS ordenados por ID.
- `meta_table_bytes`: tabla binaria big-endian.
- `name_table_bytes`: tabla de nombres ASCII con NUL final.
- `header_prefix`: primeros `0x5A0` bytes de cabecera con campos estructurales conocidos.
- offsets y tamaños calculados para body/PFS/PKG.

## Límites importantes

Esta etapa NO produce un PKG instalable. No escribe los payloads del cuerpo ni el PFS, no calcula digests, no genera `ENTRY_KEYS`, `IMAGE_KEY`, `LICENSE_DAT` o `LICENSE_INFO` criptográficamente, no cifra entradas, no crea hash de cabecera ni firma RSA. Los campos digest y firma permanecen en cero deliberadamente. Esos bloques se implementarán y validarán por separado antes de integrar un botón de compilación.

## Prueba en Linux (host)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  tests/pkg_container_writer_selftest.cpp \
  -o pkg_container_writer_stage4_2a_test

./pkg_container_writer_stage4_2a_test "/ruta/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

La prueba compara byte a byte la tabla METAS y la tabla de nombres contra el PKG real y contrasta los offsets/campos estructurales principales.

## Prueba Android ARM64 (Code on the Go / AndroidIDE)

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"

"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  tests/pkg_container_writer_selftest.cpp \
  -lc++_shared \
  -o pkg_container_writer_stage4_2a_test

cp pkg_container_writer_stage4_2a_test "$HOME/stage4_2a_test"
chmod 700 "$HOME/stage4_2a_test"
"$HOME/stage4_2a_test" "/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

## Estado

Implementación independiente preparada y validada en host. La compilación y ejecución ARM64 deben confirmarse en el dispositivo antes de marcar 4.2A como completada.
