# PS4 Theme Studio Mobile — Etapa 4.2B: PKG Digest Engine

## Objetivo

Añadir un verificador C++17, portable y sin dependencias criptográficas externas, para comprobar los digests SHA-256 estructurales de un PKG de tema PS4. Es una etapa de **lectura y auditoría**: no escribe ni modifica paquetes.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_digest_engine.h`
- `app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp`
- `tests/pkg_digest_engine_selftest.cpp`

## Qué verifica

1. Estructura básica de la cabecera `7fCNT`, conteo y rango de entradas, tabla de metadatos, cuerpo y PFS.
2. SHA-256 de la cabecera externa almacenado en `0xFE0` (hash de `[0, 0xFE0)`).
3. Digest PFS de los primeros `0x10000` bytes y digest del PFS exterior completo.
4. Digest individual de cada entrada de metadatos (el slot 0 de `.digests` es el sentinel nulo usado por LibOrbisPkg).
5. Hash de la tabla `.digests` y hash del cuerpo completo.
6. `SC_ENTRIES1_HASH` y `SC_ENTRIES2_HASH`. El segundo usa exactamente `sc_entry_count * 0x20` bytes iniciales de `.metas`.
7. Los valores `HeaderDigest` y `GameDigest` de la entrada `GENERAL_DIGESTS`.
8. Opcionalmente, `ParamDigest`, `MajorParamDigest` y `ContentDigest` si el llamador proporciona el `param.sfo` serializado en texto claro y el `CreateMajorParamString()` exacto de LibOrbisPkg.

## Qué NO hace

- No firma la cabecera RSA ni comprueba la firma RSA del fabricante.
- No descifra entradas cifradas ni deriva claves de producción.
- No crea el PKG completo, no genera claves de entrada, no reemplaza `PkgWriter` y no convierte un PKG debug en retail.
- No afirma que un paquete sea instalable solo porque los digests estructurales coincidan.

Las entradas cifradas sí se hashean en su forma almacenada dentro del PKG, que es lo que usa la tabla `.digests` de LibOrbisPkg. La verificación del `param.sfo` en texto claro requiere que el llamador entregue el archivo original antes de cifrar.

## Base técnica contrastada

Implementación comparada con `maxton/LibOrbisPkg`, principalmente:

- `LibOrbisPkg/PKG/Pkg.cs`: `CreateMajorParamString()`, `ComputeContentDigest()`, `ComputeHeaderDigest()`, `CalcGeneralDigests()`.
- `LibOrbisPkg/PKG/PkgBuilder.cs`: `FinishPkg()` y `CalcBodyDigests()`.
- `LibOrbisPkg/PKG/PkgWriter.cs`: offsets de campos de cabecera.
- `LibOrbisPkg/PKG/Entry.cs`: estructura de metadatos y mapa de `GeneralDigest`.

Repositorio: https://github.com/maxton/LibOrbisPkg

## Compilación de prueba en Linux

Desde la raíz del proyecto:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp \
  tests/pkg_digest_engine_selftest.cpp \
  -o pkg_digest_engine_stage4_2b_test
```

Ejecutar con el PKG de referencia:

```bash
./pkg_digest_engine_stage4_2b_test "/ruta/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

## Compilación Android ARM64 en AndroidIDE / Code on the Go

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"

"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp \
  tests/pkg_digest_engine_selftest.cpp \
  -o pkg_digest_engine_stage4_2b_test
```

Ejecutarlo desde `$HOME` para evitar restricciones de ejecución del almacenamiento compartido:

```bash
cp pkg_digest_engine_stage4_2b_test "$HOME/pkg_digest_engine_stage4_2b_test"
chmod 700 "$HOME/pkg_digest_engine_stage4_2b_test"
"$HOME/pkg_digest_engine_stage4_2b_test" \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

El resultado correcto debe terminar con `RESULT=PASS`, mostrar cero digests incorrectos en la referencia y aprobar las pruebas negativas que alteran una copia temporal del PFS y del cuerpo. `CHECKS_SKIPPED` es normal para la firma RSA y para los digests que necesitan el `param.sfo` descifrado.

## Integración

Esta entrega agrega el motor y su self-test, pero no cambia todavía `CMakeLists.txt`, JNI ni `MainActivity.kt`. Primero se valida el comportamiento en Android ARM64 con el PKG real. La integración JNI y la conexión con el generador de PKG se harán después de aprobar esta etapa.
