# Etapa 3B.3.5 — escritura por bloques

## Objetivo
Añadir `write_outer_pfs_image_file_streaming()`, que escribe la imagen externa en orden físico con un único búfer de trabajo de 64 KiB. No crea una segunda imagen completa en RAM.

## Archivos
- `app/src/main/cpp/pkg_engine/pfs_external_stream.h`
- `app/src/main/cpp/pkg_engine/pfs_external_stream.cpp`
- `tests/pfs_external_stream_selftest.cpp`

No se modifican JNI, Gradle, `pkg_engine_core`, ni los archivos del conversor de audio.

## Compilación ARM64 (Android / NDK)
Ejecutar desde la raíz del proyecto. Es un único comando:
```bash
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_file.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp tests/pfs_external_stream_selftest.cpp -lc++_shared -o pfs_stream_stage3b3_5_test
```

## Ejecución
```bash
mkdir -p "$HOME/stage3b3_5_test"
cp pfs_stream_stage3b3_5_test "$HOME/stage3b3_5_test/"
chmod 700 "$HOME/stage3b3_5_test/pfs_stream_stage3b3_5_test"
"$HOME/stage3b3_5_test/pfs_stream_stage3b3_5_test"
```

## Salida esperada
```text
OK: block-streamed PFS output, bounded 64 KiB working block, byte-for-byte match with in-memory assembler, direct and single-indirect payloads, exact sizes and invalid-layout rejection
BLOCK_SIZE=65536 SMALL_PFSC_BYTES=131072 INDIRECT_PFSC_BYTES=917504 INDIRECT_ENTRIES=2 METAL_PFSC_BLOCKS=106
```

## Notas y límites
- El escritor emite un bloque de 64 KiB cada vez y no reserva un vector del tamaño de la imagen externa.
- El `pfsc_payload` completo sigue siendo suministrado como `std::vector<uint8_t>`; la próxima optimización podrá leer también el PFSC desde archivo por bloques.
- Se escribe primero a `destino.streaming.tmp` y luego se usa `rename()` para publicar el resultado. El destino anterior se conserva si falla la validación o la escritura previa al rename.
- Las firmas HMAC de referencias indirectas siguen en cero y AES-XTS no se aplica. No es un PFS final ni debe instalarse en PS4.
- Esta prueba compara con el ensamblador en memoria del propio proyecto; no sustituye validación externa con LibOrbisPkg.
