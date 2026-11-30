# PS4 Theme Studio Mobile — Etapa 4.2G
## Validación de integridad y reconstrucción byte por byte del contenedor

### Objetivo

Comprobar que los módulos independientes de las etapas 4.2A, 4.2B y 4.2C pueden leer, verificar y reconstruir el contenedor del PKG de referencia sin alterar ningún byte del encabezado, del cuerpo ni del PFS externo.

Esta entrega agrega únicamente una prueba C++ y un script de ejecución. No sustituye ni modifica los módulos del proyecto.

### Requisitos previos

Deben estar aplicados en el proyecto los patches anteriores que aportan:

- `app/src/main/cpp/pkg_engine/pkg_container_writer.cpp/.h` (Etapa 4.2A)
- `app/src/main/cpp/pkg_engine/pkg_body_writer.cpp/.h` (Etapa 4.2C)
- `app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp/.h` (Etapa 4.2B)

La prueba usa el PKG de referencia ya empleado en las etapas anteriores:

`Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg`

SHA-256 esperado del PKG:

`3370c4a3084f8b3c9a52088f18912097e56f0464b64c5712958e7a10889d4ec2`

### Comprobaciones incluidas

1. Cabecera `7F 43 4E 54`, Content ID, tamaño declarado y rangos body/PFS.
2. Las 12 entradas de metadata: IDs únicos y ordenados, campos reservados a cero, alineación de `0x10`, tamaños, límites y ausencia de solapamientos.
3. Tabla `ENTRY_NAMES`: bytes ASCII, terminadores NUL y offsets dentro de la tabla.
4. Correspondencia entre la tabla METAS de la cabecera y el payload de la entrada METAS.
5. Identificación del conjunto cifrado real: entradas `0x20`, `0x400` y `0x401`.
6. Los digests disponibles del PKG mediante el verificador 4.2B.
7. Regeneración de METAS y ENTRY_NAMES y reconstrucción del body con el Body Writer.
8. Comparación del body reconstruido y del archivo PKG completo, byte por byte.
9. Confirmación de que los 7,405,568 bytes del PFS externo, el encabezado y el resto del archivo permanecen intactos.
10. Pruebas negativas: se modifica deliberadamente un byte del PFS, un byte de ICON0_PNG (entrada sin cifrar) y un byte reservado de metadata; los verificadores deben detectar/rechazar esas mutaciones.

### Instalación del patch

Extrae el contenido de este ZIP en la raíz de:

`PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA/`

El patch añade:

- `tests/pkg_container_integrity_selftest.cpp`
- `tests/run_pkg_container_integrity_selftest.sh`
- este README

No sobrescribe código de la aplicación, no cambia `CMakeLists.txt`, JNI, Kotlin, recursos ni el conversor de audio.

### Compilación y ejecución en Android ARM64

Desde la raíz del proyecto en Code on the Go / AndroidIDE:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
OUT="$HOME/pkg_container_integrity_stage4_2g_test"
PKG="/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"

"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_body_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp \
  tests/pkg_container_integrity_selftest.cpp \
  -lc++_shared \
  -o "$OUT" && chmod 700 "$OUT" && \
  LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}" \
  "$OUT" "$PKG"
```

El ejecutable se guarda en `$HOME` para evitar problemas de permisos al ejecutar desde almacenamiento compartido. Si el PKG está en otra carpeta, cambia únicamente la variable `PKG`.

### Resultado esperado

Al final deben aparecer estos valores:

```text
PASS: all 12 generated metadata records match the reference
PASS: ENTRY_NAMES table matches byte-for-byte
PASS: reconstructed body matches byte-for-byte
PASS: complete PKG remains byte-identical; header and external PFS are untouched
PASS: PFS image mutation is detected by digest verification
PASS: unencrypted body-entry mutation is detected by digest verification
PASS: non-zero metadata reserved byte is rejected
ENTRY_COUNT=12
ENCRYPTED_ENTRY_COUNT=3
DIGEST_CHECKS_PASSED=13
DIGEST_CHECKS_FAILED=0
DIGEST_CHECKS_SKIPPED=5
RESULT=PASS
```

Los cinco `SKIP` son límites conocidos del verificador 4.2B: digest de `param.sfo` plaintext, major-param digest, content digest dependiente del major-param, firma RSA del header y digest plaintext de las entradas cifradas. No son fallos de las 13 comprobaciones ejecutadas. La Etapa 4.2F ya validó separadamente las tres entradas cifradas reales mediante comparación ciphertext byte por byte.

### Validación realizada en host para este patch

- GCC 14, C++17, `-Wall -Wextra -Werror`: PASS.
- Clang 17, C++17, `-Wall -Wextra -Werror`: PASS.
- Clang AddressSanitizer + UndefinedBehaviorSanitizer: PASS.
- PKG de referencia: estructura válida, 13 digests aprobados, 0 fallos y 5 comprobaciones omitidas por los límites descritos.
- Reconstrucción del body: 1,564,672 bytes, coincidencia exacta.
- PFS externo conservado: 7,405,568 bytes.
- Comparación del archivo completo después de reconstruir el body: coincidencia byte por byte.

La ejecución Android ARM64 todavía debe realizarse en el dispositivo antes de marcar esta etapa como completada allí.

### Límites explícitos

- Es una prueba de integridad/reconstrucción contra este PKG de referencia, no un generador de PKG.
- No escribe un PKG nuevo en almacenamiento, no cambia firmas ni digests.
- No verifica ni genera la firma RSA.
- No demuestra que un PKG reconstruido desde cero sea instalable.
- No modifica ni integra el conversor de audio.
- No altera el proyecto APK ni añade controles a la interfaz.
