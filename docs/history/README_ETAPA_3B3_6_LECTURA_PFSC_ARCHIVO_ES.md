# Etapa 3B.3.6 — lectura del PFSC desde archivo

## Objetivo

Esta etapa añade una variante de la escritura por bloques que recibe la ruta del PFSC de entrada, en lugar de recibir todos sus bytes en un `std::vector<uint8_t>`.

La nueva función es:

```cpp
uint64_t write_outer_pfs_image_file_streaming_from_file(
    const std::string& output_path,
    const std::string& input_pfsc_path,
    const PfsExternalLayout& layout);
```

Archivos nuevos:

- `app/src/main/cpp/pkg_engine/pfs_external_source_stream.h`
- `app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp`
- `tests/pfs_external_source_stream_selftest.cpp`

## Funcionamiento

1. Abre el PFSC como archivo binario y comprueba que sea un archivo regular.
2. Obtiene su tamaño real y lo compara con `layout.inodes[3].logical_size` y con el número de bloques del layout.
3. Rechaza rutas vacías, un origen inexistente, una fuente de tamaño incorrecto y los casos donde el origen y el destino identifican el mismo archivo.
4. Construye la imagen externa en un archivo temporal, escribiendo un bloque externo de 64 KiB cada vez.
5. Lee del PFSC solamente los bytes necesarios para el bloque de datos actual. El resto del bloque final queda rellenado con ceros.
6. Comprueba que se hayan leído todos los bytes previstos y que no aparezcan bytes adicionales al final del archivo.
7. Cierra el archivo temporal y lo publica con `rename()` únicamente después de completar la escritura.

El PFSC de entrada no se carga completo en RAM. Se mantiene un búfer de transferencia de 65,536 bytes, además de los metadatos acotados del layout y de las estructuras de cabecera/inodos. Esta etapa todavía no integra la función en JNI, Gradle ni el flujo de generación de PKG de la aplicación.

## Compilación en Android (ARM64)

Desde la raíz del proyecto, ejecuta primero:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
```

Compila con este comando completo en **una sola línea**:

```bash
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp tests/pfs_external_source_stream_selftest.cpp -lc++_shared -o pfs_source_stream_stage3b3_6_test
```

Si la compilación termina sin errores, copia el ejecutable al almacenamiento privado de la aplicación antes de ejecutarlo. La carpeta compartida `Download` puede estar montada con `noexec`:

```bash
mkdir -p "$HOME/stage3b3_6_test"
cp pfs_source_stream_stage3b3_6_test "$HOME/stage3b3_6_test/"
chmod 700 "$HOME/stage3b3_6_test/pfs_source_stream_stage3b3_6_test"
"$HOME/stage3b3_6_test/pfs_source_stream_stage3b3_6_test"
```

El test crea temporalmente archivos `.pfsc` y `.pfs` en el directorio de trabajo actual y los elimina al finalizar.

## Salida esperada

```text
OK: file-backed PFSC streaming, bounded 64 KiB working block, byte-for-byte match with in-memory assembler, direct and single-indirect payloads, exact source-size checks, same-file rejection and destination preservation
BLOCK_SIZE=65536 SMALL_PFSC_BYTES=131072 INDIRECT_PFSC_BYTES=917504 INDIRECT_ENTRIES=2 METAL_PFSC_BLOCKS=106 WORKING_BUFFER_BYTES=65536
```

## Alcance y limitaciones

- La prueba compara el archivo resultante byte por byte con `build_outer_pfs_image()` para PFSC de 2, 14 y 106 bloques.
- Comprueba el caso directo, el caso con bloque indirecto, tamaños de origen incorrectos, origen inexistente, identidad entre origen y destino y preservación del destino ante errores.
- La escritura sigue siendo una imagen PFS externa de desarrollo sin HMAC de bloques y sin aplicar AES-XTS. No se debe instalar en PS4.
- Aún falta probar esta nueva función en ARM64 en el teléfono y, posteriormente, validar un artefacto con una herramienta externa real como LibOrbisPkg.
- No se modifican el conversor de audio, `themeaudio_jni.cpp`, archivos JNI, Gradle ni `pkg_engine_core`.
