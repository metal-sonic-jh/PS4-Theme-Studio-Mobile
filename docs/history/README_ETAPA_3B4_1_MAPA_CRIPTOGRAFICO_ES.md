# Etapa 3B.4.1 — mapa criptográfico del PFS externo

## Objetivo

Esta etapa documenta y convierte en una estructura comprobable el orden de firmas HMAC-SHA256 y sectores AES-XTS que usa el constructor de PFS externo de LibOrbisPkg. **No cifra ni firma el archivo PFS**. Prepara el plan exacto que se usará en las etapas de ejecución posteriores.

## Archivos nuevos

- `app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.h`
- `app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp`
- `tests/pfs_external_crypto_plan_selftest.cpp`
- Este README y `VALIDACION_ETAPA_3B4_1_MAPA_CRIPTOGRAFICO_ES.md`

No se reemplaza ningún archivo de la aplicación. El conversor de audio, JNI y Gradle permanecen intactos.

## Reglas confirmadas en LibOrbisPkg

### 1. Derivación de claves

El EKPFS se deriva con `ComputeKeys(ContentId, Passcode, 1)`. La entrada final a SHA-256 concatena:

1. SHA-256 del índice de cuatro bytes en big-endian.
2. SHA-256 del Content ID ASCII de 36 caracteres rellenado con ceros hasta 48 bytes.
3. El passcode ASCII de 32 caracteres.

Desde EKPFS y el `Seed` de 16 bytes:

- índice 1: HMAC-SHA256 para las claves AES-XTS; primeros 16 bytes = tweak key y siguientes 16 = data key.
- índice 2: HMAC-SHA256 para la clave de firma PFS.

### 2. Orden de firma

LibOrbisPkg firma primero los bloques de datos (`data_sigs`). Después procesa la pila `final_sigs` en orden LIFO, de modo que la metadata dependiente se autentica después de sus bloques inferiores:

1. Bloques de datos de `uroot` y `pfs_image.dat`.
2. Bloques indirectos, después de que sus entradas de datos ya tienen HMAC.
3. Flat Path Table (FPT).
4. Directorio super-root.
5. Bloque(s) de inodos, cuya referencia firmada está en la cabecera.
6. Cabecera PFS, al final.

Cada referencia firmada ocupa 36 bytes: 32 bytes de HMAC-SHA256 y un índice de bloque de 32 bits. El HMAC de la cabecera usa el rango inicial de `0x5A0` bytes y se escribe en `0x380`.

### 3. AES-XTS

- Tamaño de sector XTS: `0x1000` bytes (4 KiB).
- El primer sector cifrado es el sector 16; los primeros 64 KiB (bloque PFS 0) no se cifran.
- Se omiten todos los sectores pertenecientes al `emptyBlock` (bloque 4 en el perfil de LibOrbisPkg revisado), es decir, sectores 64 a 79.
- Los demás sectores hasta el final de la imagen se cifran, cada uno con su propio número de sector little-endian como unidad XTS.
- El cifrado ocurre después de completar las firmas HMAC.

## Interfaz nueva

```cpp
PfsExternalCryptoPlan make_pfs_external_crypto_plan(
    const PfsExternalLayout& layout);
```

Devuelve:

- `data_signatures`: operaciones HMAC de datos en el orden de ejecución.
- `final_signatures`: operaciones de metadata en orden de dependencia.
- `xts_sectors`: sectores que deben cifrarse, con índice y offset de byte.
- Parámetros explícitos de bloque, sector, primer sector cifrado y emptyBlock.

El plan falla de forma segura si la imagen no coincide con el perfil externo soportado (cuatro inodos, un bloque de inodos, un FPT de hasta doce bloques y como máximo un bloque indirecto simple para el payload).

## Compilación host

Desde la raíz del proyecto:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iapp/src/main/cpp/pkg_engine app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp tests/pfs_external_crypto_plan_selftest.cpp -o /tmp/pfs_crypto_plan_test
/tmp/pfs_crypto_plan_test
```

## Compilación Android ARM64

Configurar NDK y sysroot como en las etapas anteriores:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
```

Compilar en **una sola línea**:

```bash
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp tests/pfs_external_crypto_plan_selftest.cpp -lc++_shared -o pfs_crypto_plan_stage3b4_1_test
```

Ejecutar desde el almacenamiento privado de la app:

```bash
mkdir -p "$HOME/stage3b4_1_test"
cp pfs_crypto_plan_stage3b4_1_test "$HOME/stage3b4_1_test/"
chmod 700 "$HOME/stage3b4_1_test/pfs_crypto_plan_stage3b4_1_test"
"$HOME/stage3b4_1_test/pfs_crypto_plan_stage3b4_1_test"
```

## Salida esperada

```text
OK: PFS crypto execution plan, LibOrbisPkg signature dependency order, HMAC slot offsets, XTS sector 16 start, empty-block exclusion, EKPFS/subkey known answers and independent AES-XTS-128 reference vector
SMALL_SIGS=7 SMALL_XTS_SECTORS=96 INDIRECT_SIGS=20 INDIRECT_XTS_SECTORS=304 METAL_DATA_SIGS=107 METAL_FINAL_SIGS=5 METAL_XTS_SECTORS=1776 METAL_OUTER_BLOCKS=113
```

## Qué no hace todavía

- No calcula ni escribe HMAC en `pfs_image.dat`.
- No cifra ningún sector AES-XTS.
- No genera una firma RSA ni el PKG final.
- No valida todavía el archivo final con el ejecutable real de LibOrbisPkg ni con la PS4.

La siguiente subetapa debe implementar el firmador por bloques sobre una copia de trabajo y comparar cada HMAC/offset con un lector independiente antes de habilitar la mutación del PFS de producción.
