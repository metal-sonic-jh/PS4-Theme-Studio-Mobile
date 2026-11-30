# Etapa 3B.3.4 — escritura física del archivo PFS

## Archivos
- `app/src/main/cpp/pkg_engine/pfs_external_file.h`
- `app/src/main/cpp/pkg_engine/pfs_external_file.cpp`
- `tests/pfs_external_file_selftest.cpp`

## Función
`write_outer_pfs_image_file(output_path, layout, pfsc_payload)`

Construye la imagen mediante `build_outer_pfs_image`, la escribe como archivo binario, fuerza `flush`, comprueba errores de escritura/cierre y devuelve el número de bytes escritos.

La imagen se construye y valida en memoria ANTES de abrir el destino. Por eso, un layout/payload inválido no trunca un archivo anterior. La prueba verifica lectura posterior byte por byte.

## Compilación Android ARM64
Desde la raíz del proyecto, con `NDK` y `SYS` ya definidos:

```sh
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
  app/src/main/cpp/pkg_engine/pfs_external_file.cpp \\
  tests/pfs_external_file_selftest.cpp \\
  -lc++_shared -o pfs_file_stage3b3_4_test
```

Ejecutar desde almacenamiento privado:

```sh
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p "$HOME/stage3b3_4_test"
cp pfs_file_stage3b3_4_test "$HOME/stage3b3_4_test/"
chmod 700 "$HOME/stage3b3_4_test/pfs_file_stage3b3_4_test"
"$HOME/stage3b3_4_test/pfs_file_stage3b3_4_test"
```

Salida esperada:

```text
OK: filesystem PFS image writing, exact file size, byte-for-byte readback, empty-path rejection, invalid-layout rejection and preservation of existing output
PFSC_BYTES=131072 OUTER_BYTES=524288 READBACK_BYTES=524288
```

## Alcance y limitaciones
- Escribe una imagen PFS externa PRELIMINAR sin firmas HMAC y sin cifrado AES-XTS.
- La prueba usa un PFSC sintético de dos bloques; no genera aún el archivo real de Metal Sonic.
- Esta implementación crea primero la imagen completa en RAM y luego la escribe. Todavía no es escritura por bloques/streaming.
- No integra JNI, interfaz Android, Gradle ni `pkg_engine_core`.
- No modifica ningún archivo del conversor de audio.
- No instalar ni probar este archivo en PS4. Todavía no es un PFS final.
- Esta prueba valida escritura y lectura exacta en el sistema de archivos Android; no sustituye a LibOrbisPkg.
