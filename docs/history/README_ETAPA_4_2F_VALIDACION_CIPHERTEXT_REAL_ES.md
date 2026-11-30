# Etapa 4.2F — Validación de cifrado contra ciphertext real

## Objetivo

Comprobar que el motor C++ de PS4 Theme Studio reproduce exactamente las entradas cifradas de un PKG real creado con LibOrbisPkg 0.5. Esta etapa no genera un PKG ni modifica el proyecto Android; añade una prueba independiente de regresión.

## PKG de referencia fijado

- Archivo: `Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg`
- Tamaño: `8,978,432` bytes
- SHA-256: `3370c4a3084f8b3c9a52088f18912097e56f0464b64c5712958e7a10889d4ec2`
- Content ID: `UP0001-MSJH00000_00-METALSONICTHEME0`
- Passcode usado al construir la referencia: 32 caracteres `0`
- Entradas en la tabla: 12
- Tabla metadata: `0x2A80`
- Body: offset `0x2000`, tamaño `0x17E000`

## Entradas cifradas encontradas

Se detectaron **tres** entradas con el bit `0x80000000` de `Flags1` activo. La entrada `0x20` tiene `Flags1=0xE0000000`, por lo que también debe pasar por el cifrado; no basta con buscar únicamente el valor exacto `0x80000000`.

| ID | Flags1 | Flags2 | KeyIndex | Offset | Tamaño |
|---:|---:|---:|---:|---:|---:|
| `0x20` | `0xE0000000` | `0x3000` | 3 | `0x2800` | 256 bytes |
| `0x400` | `0x80000000` | `0x3000` | 3 | `0x2DA0` | 1,024 bytes |
| `0x401` | `0x80000000` | `0x2000` | 2 | `0x31A0` | 512 bytes |

Los hashes de plaintext esperados se obtuvieron con una implementación independiente de AES-128-CBC (biblioteca Python `cryptography`) y SHA-256 (`hashlib`), usando la derivación de clave del formato LibOrbisPkg 0.5. El patch no almacena el plaintext; solo contiene los hashes de verificación y las características esperadas de cada entrada.

## Cómo aplicar

Extrae el ZIP en la raíz del proyecto `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`. El único archivo nuevo que se agrega al proyecto es:

`tests/pkg_reference_ciphertext_selftest.cpp`

No sobrescribe archivos de audio, Kotlin, JNI, PFS ni los motores de etapas anteriores.

## Compilación y ejecución en Android ARM64

Desde la raíz del proyecto, en el terminal de Code on the Go / AndroidIDE:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
CXX="$NDK/bin/clang++"
OUT="$HOME/pkg_reference_ciphertext_stage4_2f_test"
PKG="/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"

"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$NDK/sysroot" \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp \
  app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp \
  tests/pkg_reference_ciphertext_selftest.cpp \
  -o "$OUT" && chmod 700 "$OUT" && "$OUT" "$PKG"
```

Asegúrate de que `Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg` exista en `Download`. Si el archivo está en otra carpeta, cambia solamente el valor de `PKG`.

## Salida esperada

```text
PASS: real PKG entry 0x20 (key index 3, 256 bytes)
PASS: real PKG entry 0x400 (key index 3, 1024 bytes)
PASS: real PKG entry 0x401 (key index 2, 512 bytes)
PASS: original PKG ciphertext matches regenerated ciphertext byte-for-byte
PASS: independent plaintext digests match for all encrypted entries
REFERENCE_ENCRYPTED_ENTRIES=3
RESULT=PASS
```

## Validación realizada en este entorno

- GCC C++17 con `-Wall -Wextra -Werror`: PASS.
- Clang C++17 con `-Wall -Wextra -Werror`: PASS.
- Clang AddressSanitizer + UndefinedBehaviorSanitizer: PASS.
- Las tres entradas reales se descifraron y sus hashes de plaintext coincidieron con los hashes independientes.
- El motor regeneró las tres entradas cifradas exactamente, comparando todos los bytes contra el ciphertext original del PKG.
- Resultado local: `REFERENCE_ENCRYPTED_ENTRIES=3`, `RESULT=PASS`.

**Pendiente:** repetir la misma prueba con la compilación Android ARM64. La etapa 4.2F no firma PKG, no calcula digests nuevos y no declara listo un generador completo.
