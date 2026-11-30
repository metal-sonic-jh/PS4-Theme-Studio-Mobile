# PS4 Theme Studio Mobile — Etapa 4.2D
## Entry Encryption Engine (AES-128-CBC compatible con LibOrbisPkg 0.5)

### Qué añade
- `app/src/main/cpp/pkg_engine/pkg_entry_encryption.h/.cpp`
- Serialización de `MetaEntry` a 32 bytes: seis `uint32` big-endian y ocho bytes cero.
- Derivación de clave por entrada usando la función `derive_content_key()` ya existente en `pkg_engine_crypto`.
- Derivación `SHA256(meta_bytes || content_key)`.
- AES-128-CBC sin padding, usando las primitivas AES ya implementadas en `pkg_engine_crypto`.
- Cifrado y descifrado simétricos, validación de flags, key index, longitud y tamaño de metadata.
- Self-test independiente.

### Compatibilidad replicada
Se contrastó la implementación con LibOrbisPkg 0.5, commit:
`643477263b2644e0803e0f58b8726ea4e3f3b7d4`

Archivos de referencia consultados:
- `LibOrbisPkg/PKG/Entry.cs`
- `LibOrbisPkg/Util/Crypto.cs`

Reglas reproducidas:
1. `keyIndex = (Flags2 & 0xF000) >> 12`.
2. `contentKey = ComputeKeys(contentId, passcode, keyIndex)`.
3. `ivKey = SHA256(serializedMetaEntry32 || contentKey32)`.
4. AES key = `ivKey[16..31]`; IV = `ivKey[0..15]`.
5. AES-128-CBC, sin padding. El tamaño debe ser múltiplo de 16.

### Integración en el proyecto
El nuevo `.cpp` depende de `pkg_engine_crypto.h/.cpp`, que ya existen en la base 0.3.2. No reemplaza ni modifica esos archivos. Cuando se cree/vincule el target nativo `themepkg`, añadir `pkg_entry_encryption.cpp` a ese target junto con `pkg_engine_crypto.cpp` (no añadirlo al target `themeaudio`). Esta etapa no modifica CMake porque el CMake actual solo construye el conversor `themeaudio`.

### Prueba en Android ARM64 (Code on the Go / AndroidIDE)
Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
"$NDK/bin/clang++" --target=aarch64-linux-android24 --sysroot="$SYS" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
  -I app/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp \
  app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp \
  tests/pkg_entry_encryption_selftest.cpp \
  -o "$HOME/pkg_entry_encryption_stage4_2d_test"

chmod 700 "$HOME/pkg_entry_encryption_stage4_2d_test"
"$HOME/pkg_entry_encryption_stage4_2d_test"
```

Salida esperada:

```text
PASS: 32-byte MetaEntry serialization
PASS: NIST AES-128-CBC known vector
PASS: PKG entry AES-CBC round trip (key index 3)
PASS: metadata-bound key derivation
PASS: invalid flags, lengths and identifiers rejected
RESULT=PASS
```

### Restricciones importantes
- Esta etapa no crea un PKG completo, no genera `ENTRY_KEYS`, no realiza RSA, no calcula/firma digests y no firma el encabezado.
- No se debe cambiar ningún campo de `MetaEntry` después de cifrar: `id`, `name_table_offset`, `flags1`, `flags2`, `data_offset` y `data_size` participan en la derivación de la clave.
- El `data_size` entregado debe corresponder al buffer de entrada. El tamaño debe ser múltiplo de 16; no se agrega padding.
- La prueba usa un passcode de depuración de 32 ceros y datos sintéticos. No constituye prueba de instalación en PS4.
- No se ha afirmado compatibilidad retail ni firmado retail.
- Audio: sin cambios.

### Resultado de validación local
- GCC C++17 `-Wall -Wextra -Werror`: PASS.
- Clang C++17 `-Wall -Wextra -Werror`: PASS.
- Clang ASan + UBSan: PASS.
- Vector AES-128-CBC NIST SP 800-38A: PASS.
- Round-trip cifrar/descifrar: PASS.
