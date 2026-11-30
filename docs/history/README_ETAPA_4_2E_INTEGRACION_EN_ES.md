# PS4 Theme Studio — Etapa 4.2E

## Objetivo
Integrar el escritor del body de 4.2C con el motor de cifrado de entradas de 4.2D. Esta etapa recibe payloads en claro, consulta `Flags1` de cada registro de metadata y cifra únicamente las entradas marcadas con `0x80000000` antes de delegar la escritura al body writer.

## Archivos nuevos
- `app/src/main/cpp/pkg_engine/pkg_body_encryption_integration.h`
- `app/src/main/cpp/pkg_engine/pkg_body_encryption_integration.cpp`
- `tests/pkg_body_encryption_integration_selftest.cpp`
- `tests/run_pkg_body_encryption_integration_selftest.sh`

## Dependencias ya existentes
La integración utiliza los módulos de las etapas anteriores:
- 4.2A: `pkg_container_writer.h/.cpp`
- 4.2C: `pkg_body_writer.h/.cpp`
- 4.2D: `pkg_entry_encryption.h/.cpp`
- Base: `pkg_engine_crypto.h/.cpp`

No reemplazar ni modificar el conversor de audio.

## Aplicación
Extraer el ZIP en la raíz del proyecto Android, conservando las rutas. El patch es incremental; no reemplaza los módulos anteriores. Agregar `pkg_body_encryption_integration.cpp` a la lista de fuentes nativas del módulo que compile `pkg_engine` (CMake/Android.mk/Gradle externalNativeBuild correspondiente). No añadirlo al módulo `themeaudio` si ese módulo solo contiene el conversor de audio.

## Prueba host
Desde la raíz del proyecto:

```bash
bash tests/run_pkg_body_encryption_integration_selftest.sh
```

Para Clang:

```bash
CXX=clang++ bash tests/run_pkg_body_encryption_integration_selftest.sh
```

## Prueba Android ARM64 con NDK
Desde la raíz del proyecto, usando el NDK ya configurado en AndroidIDE/Code on the Go:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
CXX="$NDK/bin/clang++"
OUT="$HOME/pkg_body_encryption_stage4_2e_test"
"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$NDK/sysroot" \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_body_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_entry_encryption.cpp \
  app/src/main/cpp/pkg_engine/pkg_body_encryption_integration.cpp \
  tests/pkg_body_encryption_integration_selftest.cpp \
  -o "$OUT" && chmod 700 "$OUT" && "$OUT"
```

## Qué valida
1. La entrada marcada como cifrada se transforma antes de escribirse.
2. El descifrado con la misma metadata recupera el plaintext original.
3. Una entrada sin el bit `Encrypted` conserva exactamente sus bytes.
4. Los offsets y longitudes del body se mantienen.

## Límites importantes
- La prueba actual es una prueba de integración sintética basada en el layout de referencia; **no** compara todavía el ciphertext generado contra una entrada cifrada extraída de un PKG real.
- No crea un PKG completo: no escribe/finaliza el header, no calcula todos los digests posteriores al body, no escribe PFS y no genera firma RSA.
- No produce todavía un PKG instalable ni una APK integrada.
- Las entradas cifradas deben tener longitud múltiplo de 16, como exige `PaddingMode.None` de LibOrbisPkg.

## Resultado host verificado
GCC C++17: PASS. Clang C++17: PASS. GCC con AddressSanitizer + UndefinedBehaviorSanitizer: PASS.
