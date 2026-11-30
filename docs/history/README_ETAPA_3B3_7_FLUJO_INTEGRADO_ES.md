# Etapa 3B.3.7 — flujo integrado desde PFSC hasta PFS externo

## Objetivo

Esta etapa reúne en una sola llamada los pasos que antes se ejecutaban por separado:

1. Inspeccionar el archivo PFSC de entrada y obtener su tamaño.
2. Calcular automáticamente el layout físico del PFS externo con `calculate_outer_pfs_layout()`.
3. Leer el PFSC desde archivo y escribir la imagen externa por bloques de 64 KiB.
4. Comprobar que el archivo publicado existe, es regular y tiene exactamente el tamaño planificado.
5. Devolver el layout y los tamaños obtenidos para que una etapa superior pueda continuar.

La nueva función es:

```cpp
PfsExternalBuildResult build_outer_pfs_image_from_file(
    const std::string& output_path,
    const std::string& input_pfsc_path);
```

El resultado contiene:

- `layout`: el `PfsExternalLayout` calculado para el tamaño real del PFSC.
- `pfsc_source_size`: tamaño de entrada medido.
- `bytes_written`: tamaño externo comunicado por el escritor.

## Archivos nuevos

- `app/src/main/cpp/pkg_engine/pfs_external_pipeline.h`
- `app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp`
- `tests/pfs_external_pipeline_selftest.cpp`

No se reemplaza ningún archivo anterior.

## Compilación en Android ARM64

Desde la raíz del proyecto, configura el NDK y el sysroot:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
```

Ejecuta esta compilación en una sola línea:

```bash
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp tests/pfs_external_pipeline_selftest.cpp -lc++_shared -o pfs_pipeline_stage3b3_7_test
```

Si compila sin errores, copia el ejecutable al almacenamiento privado antes de ejecutarlo. El almacenamiento compartido `Download` puede estar montado con `noexec`:

```bash
mkdir -p "$HOME/stage3b3_7_test"
cp pfs_pipeline_stage3b3_7_test "$HOME/stage3b3_7_test/"
chmod 700 "$HOME/stage3b3_7_test/pfs_pipeline_stage3b3_7_test"
"$HOME/stage3b3_7_test/pfs_pipeline_stage3b3_7_test"
```

## Salida esperada

```text
OK: integrated PFSC-file-to-outer-PFS pipeline, automatic layout planning, bounded 64 KiB streaming, exact output-size verification, byte-for-byte reference match, direct and single-indirect layouts, missing/invalid source rejection and destination preservation
BLOCK_SIZE=65536 SMALL_PFSC_BYTES=131072 METAL_PFSC_BLOCKS=106 METAL_PFSC_BYTES=6946816 WORKING_BUFFER_BYTES=65536
```

El test compara el archivo resultante con el ensamblador en memoria para un caso pequeño y uno de 106 bloques PFSC. La comparación de referencia del test sí utiliza vectores completos; la función de producción `build_outer_pfs_image_from_file()` no carga el PFSC completo ni la imagen externa completa en memoria.

## Alcance y limitaciones

- Es un flujo integrado de desarrollo: planificación, lectura PFSC por archivo y escritura externa por bloques.
- El búfer de transferencia de datos PFSC es de 65,536 bytes. También existen estructuras acotadas para cabecera, inodos y referencias indirectas.
- Se rechazan rutas vacías, fuentes inexistentes, tamaños PFSC no admitidos y origen/destino idénticos.
- La escritura subyacente usa un temporal y publica el archivo final mediante `rename()` al terminar. Después se comprueba el tamaño del archivo publicado.
- Todavía no se aplican HMAC por bloque ni AES-XTS. La imagen producida sigue siendo una imagen PFS externa de desarrollo y no debe instalarse en PS4.
- Aún falta validación con el ejecutable real de LibOrbisPkg y posteriormente una prueba de PKG completo/PS4.
- Esta etapa no se conecta todavía a JNI, Gradle ni `pkg_engine_core`; es una API C++ independiente probada mediante su propio self-test.
- No se modifican el conversor de audio ni sus fuentes JNI.
