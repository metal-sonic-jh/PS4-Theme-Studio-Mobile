# Etapa 3A — Base criptográfica y contenedor PFSC

Este parche inicia la construcción del PFS externo, pero **no lo termina todavía**. No reemplaza ni modifica `pkg_engine_core.cpp`, JNI, Java/Kotlin, Gradle ni el convertidor de audio.

## Archivos

Copiar estos dos archivos a `app/src/main/cpp/pkg_engine/`:

- `pkg_engine_crypto.h`
- `pkg_engine_crypto.cpp`

El autotest va en `tests/pkg_engine_crypto_selftest.cpp` (puede quedar fuera del proyecto Android).

## Qué implementa

- SHA-256 y HMAC-SHA-256.
- Derivación de EKPFS a partir de `CONTENT_ID`, passcode e índice.
- Derivación de las claves de firma y de cifrado PFS.
- AES-128 en ambos sentidos.
- AES-XTS por sector (sector de 4 KiB).
- Envoltorio PFSC sin compresión: cabecera, tabla de offsets y copia exacta del PFS interno en bloques de 64 KiB.

La implementación sigue los algoritmos y convenciones del código de referencia LibOrbisPkg 0.5: endianess de los índices, orden de las claves XTS, número de sector little-endian y multiplicación de tweak.

## Prueba rápida en el teléfono con el NDK de COTG

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"

"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp \
  tests/pkg_engine_crypto_selftest.cpp \
  -lc++_shared \
  -o crypto_stage3_test
```

Ejecutar:

```bash
./crypto_stage3_test
```

La salida debe empezar con:

```text
OK: SHA-256, HMAC-SHA256, AES-128 NIST vector, AES-XTS roundtrip, PS4 key derivation
```

Para probar también la envoltura PFSC con el PFS interno recién generado:

```bash
./crypto_stage3_test \
  "/storage/emulated/0/Download/Metal_sonic_theme_inner.pfs" \
  "/storage/emulated/0/Download/Metal_sonic_theme_pfsc_stage3.dat"
```

El autotest debe indicar `PFSC wrapper byte-exact payload`. El archivo PFSC es solamente el contenedor de `pfs_image.dat`; todavía no es un PFS externo ni un PKG.

## Vectores de referencia de Metal Sonic

Para `CONTENT_ID=UP0001-MSJH00000_00-METALSONICTHEME0`, passcode de 32 ceros y seed de 16 ceros:

```text
EKPFS=c1c7f957277154a34f19daba5c4b050e9d6b26d64d0150654c64c58ea37cdbc7
Ksign=5fa47d87a3d2b4b8157722d935ac7991b52c5d45dff5227a52800f01cecb9195
Kxts_tweak=109b0c38bcfeb3de1bfaf2ef350cccf5
Kxts_data=8a94efb9b6989f918ac3742d9a479882
```

## Integración en `libthemepkg.so`

Todavía no es necesario tocar el comando de compilación principal ni generar un nuevo APK. Primero conviene ejecutar el autotest ARM64 en el teléfono. Cuando pase, el siguiente cambio integrará `pkg_engine_crypto.cpp` con el constructor de PFS externo.

## Lo que falta dentro de Etapa 3

1. Construir el filesystem externo con modo `Signed | Encrypted | UnknownFlagAlwaysSet`.
2. Generar inodes `DinodeS32` (0x2C8 bytes) y los metadatos/signatures asociados.
3. Firmar bloques de datos e índices con HMAC-SHA-256, en el orden requerido.
4. Aplicar AES-XTS únicamente a los sectores marcados, omitiendo el rango reservado por LibOrbisPkg.
5. Abrir el PFS externo con LibOrbisPkg 0.5, extraer `pfs_image.dat`, comprobar PFSC y comparar el PFS interno recuperado byte por byte.

**No usar este módulo para construir/instalar un PKG todavía.** El generador completo del PFS externo y el PKG builder siguen pendientes.
