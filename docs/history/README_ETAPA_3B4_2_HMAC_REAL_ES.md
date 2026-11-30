# Etapa 3B.4.2 — HMAC-SHA256 real (Android ARM64)

## Archivos incluidos

- `app/src/main/cpp/pkg_engine/pfs_external_hmac.h`
- `app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp`
- `tests/pfs_external_hmac_selftest.cpp`

No reemplaza módulos existentes. No modifica JNI, Gradle, `pkg_engine_core` ni el conversor de audio.

## Función

`sign_outer_pfs_image_file(image_path, layout, ekpfs)` aplica HMAC-SHA256 con la clave de firma PFS derivada del EKPFS y la semilla de la cabecera. Ejecuta los trabajos de `PfsExternalCryptoPlan` en su orden de dependencias: primero datos, después metadatos finales.

La operación trabaja sobre un temporal y solo publica el archivo firmado al terminar. Utiliza lecturas acotadas al tamaño de bloque; no carga la imagen completa en RAM. El búfer de lectura/copia y el bloque de HMAC son de hasta 64 KiB cada uno.

El slot HMAC de la cabecera está dentro de su propio rango autenticado; se pone a cero en la copia de trabajo antes de calcular ese HMAC, igual que cuando el constructor calcula la firma antes de escribirla.

## Compilar en Android

Desde la raíz del proyecto, configura:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
```

Compila en una sola línea:

```bash
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp tests/pfs_external_hmac_selftest.cpp -lc++_shared -o pfs_hmac_stage3b4_2_test
```

Ejecuta desde almacenamiento privado:

```bash
mkdir -p "$HOME/stage3b4_2_test"
cp pfs_hmac_stage3b4_2_test "$HOME/stage3b4_2_test/"
chmod 700 "$HOME/stage3b4_2_test/pfs_hmac_stage3b4_2_test"
"$HOME/stage3b4_2_test/pfs_hmac_stage3b4_2_test"
```

## Salida esperada

```text
OK: transactional and idempotent PFS HMAC-SHA256 signing, dependency-ordered data and metadata signatures, header self-slot zeroing, exact signature verification and invalid-size destination preservation
DATA_SIGNATURES=3 FINAL_SIGNATURES=4 TOTAL_SIGNATURES=7 BLOCK_SIZE=65536
```

## Alcance y limitaciones

Esta etapa implementa HMAC real sobre un archivo PFS externo de desarrollo. No cifra con AES-XTS, no crea un PKG, no integra el flujo en JNI y no prueba la compatibilidad del PFS firmado con LibOrbisPkg ni con una PS4. El planificador y los offsets deben seguir contrastándose con la versión concreta de LibOrbisPkg usada como referencia. No instalar este archivo de prueba en la consola.
