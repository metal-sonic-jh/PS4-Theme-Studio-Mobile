# Etapa 3B.4.4 — Pipeline criptográfico integrado

## Objetivo

Conectar las etapas que ya se probaron por separado para producir una imagen PFS externa completa a partir de un archivo PFSC:

1. Inspeccionar el PFSC y calcular el layout externo.
2. Construir la imagen externa mediante streaming con búfer acotado de 64 KiB.
3. Aplicar HMAC-SHA256 en el orden de dependencias definido por el plan PFS.
4. Aplicar AES-XTS-128 sobre los sectores indicados por el plan.
5. Publicar el archivo final mediante `rename` únicamente después de completar todas las fases.

## API nueva

Archivo: `app/src/main/cpp/pkg_engine/pfs_external_pipeline.h`

```cpp
themepkg::pfs::build_signed_encrypted_outer_pfs_image_from_file(
    output_path, input_pfsc_path, ekpfs);
```

El resultado `PfsExternalBuildResult` ahora informa `hmac_signed` y `aes_xts_encrypted`. Ambos deben ser `true` si la función termina correctamente.

La función usa un archivo de staging junto al destino (`.pfs-crypto-stage`). Si ese nombre ya existe, se detiene sin sobrescribirlo: inspecciona el archivo antes de reintentar. El destino anterior se conserva si falla una fase previa a la publicación. El staging se elimina al manejar una excepción.

## Orden criptográfico

- HMAC sobre la imagen PFS en claro, siguiendo `data_signatures` y después `final_signatures`.
- AES-XTS después de firmar.
- Se mantiene el encabezado inicial de 64 KiB sin cifrar y se excluye el bloque vacío reservado que señala el layout.

No ejecutar HMAC ni AES-XTS manualmente sobre el archivo final después de usar la nueva función: ya aplica ambas fases una sola vez.

## Prueba nueva

`tests/pfs_external_crypto_pipeline_selftest.cpp` comprueba:

- PFSC → PFS externo mediante streaming.
- Integración HMAC y AES-XTS en el orden previsto.
- Encabezado de 64 KiB idéntico al de la imagen firmada sin cifrar.
- Cambio del primer sector programado para AES-XTS.
- Conservación del bloque vacío reservado.
- Rechazo de PFSC inválido y preservación del destino existente.

## Compilación Android ARM64

Ejecutar desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"; SYS="$NDK/sysroot"; export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"; "$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp tests/pfs_external_crypto_pipeline_selftest.cpp -lc++_shared -o pfs_crypto_pipeline_stage3b4_4_test
```

Ejecutar desde almacenamiento privado de la aplicación (el almacenamiento compartido puede ser `noexec`):

```bash
mkdir -p "$HOME/stage3b4_4_test"; cp pfs_crypto_pipeline_stage3b4_4_test "$HOME/stage3b4_4_test/"; chmod 700 "$HOME/stage3b4_4_test/pfs_crypto_pipeline_stage3b4_4_test"; "$HOME/stage3b4_4_test/pfs_crypto_pipeline_stage3b4_4_test"
```

Salida esperada:

```text
OK: integrated PFSC streaming, dependency-ordered PFS HMAC signing, AES-XTS encryption, plaintext header preservation, reserved empty-block exclusion, atomic final publication and invalid-input destination preservation
PFSC_BYTES=131072 OUTER_BYTES=524288 EMPTY_BLOCK=4 HMAC=yes AES_XTS=yes
```

## Alcance y limitaciones

- La prueba de esta etapa valida el pipeline de imagen PFS externa, no un PKG completo.
- La función nueva todavía no está conectada al JNI, a la interfaz Android ni al flujo de generación de PKG.
- No afirmar compatibilidad final con PS4 hasta integrar la etapa en el empaquetador completo, comparar el resultado con LibOrbisPkg y probar un PKG real en la consola.
- No se modificaron los archivos del conversor de audio.
