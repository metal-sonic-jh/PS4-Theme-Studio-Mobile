# PS4 Theme Studio Mobile — Etapa 4.2H
## Extracción de PARAM_SFO, serialización compatible y validación de digests

### Resultado de esta etapa

Esta entrega añade un extractor/analizador de la entrada `PARAM_SFO` (`0x1000`) y genera los dos insumos exactos que necesita el verificador de digests 4.2B:

- `DigestInputs.param_sfo_plain`: `param.sfo` serializado según las reglas de `LibOrbisPkg.SFO.ParamSfo.Serialize()`.
- `DigestInputs.major_param_string`: cadena ASCII equivalente a `Pkg.CreateMajorParamString()`.

En el PKG de referencia, `PARAM_SFO` está sin cifrar. El extractor valida la metadata y el rango del body; si detecta el bit de cifrado en esa entrada, se detiene explícitamente. No intenta descifrarla.

### Resultado confirmado en el PKG de referencia

Archivo: `Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg`

SHA-256 del PKG esperado:

`3370c4a3084f8b3c9a52088f18912097e56f0464b64c5712958e7a10889d4ec2`

| Propiedad | Valor validado |
|---|---|
| PARAM_SFO metadata ID | `0x1000` |
| Flags de cifrado | No cifrada (`Flags1 & 0x80000000 == 0`) |
| Offset en el PKG | `0x33A0` |
| Tamaño | `0x4A4` = 1,188 bytes |
| SFO serializado por el extractor | 1,188 bytes |
| Comparación serializado vs. entrada | Idénticos byte por byte |
| ParamDigest | Coincide |
| MajorParamDigest | Coincide |
| ContentDigest | Coincide |

Cadena `major-param` exacta:

```text
ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000
```

Hashes de referencia:

```text
PARAM_SFO_SHA256=9c11cbc15487e9105b6e6add67837da53973f1be0593fd5d0d5262fcd317fb6b
MAJOR_PARAM_SHA256=7b3921d69745d088bfd68c48f76b5a8fd6a01ded34dcb93caff2fdf42442a7a7
CONTENT_DIGEST=0d58cb4a5ff07b8f6c1e372bc71d616283a02d9572d8da9a31806e7991347736
```

El verificador 4.2B pasó 16 comprobaciones y dejó solo 2 omitidas: firma RSA del encabezado y digest plaintext de entradas cifradas.

### Correspondencia con LibOrbisPkg

La implementación de referencia está fijada al commit `643477263b2644e0803e0f58b8726ea4e3f3b7d4` de `maxton/LibOrbisPkg`:

- `LibOrbisPkg/SFO/ParamSfo.cs`: `FromStream()`, `Write()`, `Serialize()` y el comportamiento `ToString()` de Integer/UTF8 values.
- `LibOrbisPkg/PKG/Pkg.cs`: `CreateMajorParamString()`, `ComputeMajorParamDigest()`, `ComputeContentDigest()` y `CalcGeneralDigests()`.
- `LibOrbisPkg/PKG/Entry.cs`: layout de `GeneralDigestsEntry` y digest flags.

La cadena major-param se construye como `ATTRIBUTE` + valor, opcionalmente `ATTRIBUTE2` + valor, seguido de `CATEGORY`, `FORMAT` y `PUBTOOLVER`. El content digest utiliza Content ID (36 bytes), 12 ceros, DRM type y content type en big-endian, el digest PFS cuando corresponde y el hash SHA-256 de major-param.

Código de referencia:

- https://github.com/maxton/LibOrbisPkg/blob/643477263b2644e0803e0f58b8726ea4e3f3b7d4/LibOrbisPkg/SFO/ParamSfo.cs
- https://github.com/maxton/LibOrbisPkg/blob/643477263b2644e0803e0f58b8726ea4e3f3b7d4/LibOrbisPkg/PKG/Pkg.cs
- https://github.com/maxton/LibOrbisPkg/blob/643477263b2644e0803e0f58b8726ea4e3f3b7d4/LibOrbisPkg/PKG/Entry.cs

### Archivos añadidos

- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp`
- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.h`
- `tests/pkg_sfo_digest_selftest.cpp`
- `tests/run_pkg_sfo_digest_selftest.sh`

La prueba usa `pkg_digest_engine.cpp/.h` de la Etapa 4.2B, que deben seguir presentes en el proyecto. No reemplaza esos archivos.

### Instalación

Extrae el ZIP en la raíz del proyecto:

`PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA/`

El patch es aditivo. No modifica `CMakeLists.txt`, JNI, Kotlin, recursos, UI ni el conversor de audio.

### Compilación y ejecución en Android ARM64

Desde la raíz del proyecto en Code on the Go / AndroidIDE:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
OUT="$HOME/pkg_sfo_digest_stage4_2h_test"
PKG="/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"

"$CXX" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIE -pie \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_digest_engine.cpp \
  app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp \
  tests/pkg_sfo_digest_selftest.cpp \
  -lc++_shared \
  -o "$OUT" && chmod 700 "$OUT" && \
  LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}" \
  "$OUT" "$PKG"
```

El binario se guarda en `$HOME` para evitar restricciones de ejecución del almacenamiento compartido. Si el PKG está en otra ruta, cambia únicamente `PKG`.

### Resultado esperado

El test debe imprimir, entre otras líneas:

```text
PASS: PARAM_SFO entry 0x1000 is present and unencrypted
PASS: LibOrbisPkg-compatible SFO serialization matches original entry byte-for-byte
PASS: CreateMajorParamString matches exact reference value
PASS: GENERAL_DIGESTS ParamDigest matches
PASS: GENERAL_DIGESTS MajorParamDigest matches
PASS: GENERAL_DIGESTS ContentDigest matches
DIGEST_CHECKS_PASSED=16 DIGEST_CHECKS_FAILED=0 DIGEST_CHECKS_SKIPPED=2
PASS: encrypted PARAM_SFO entry is rejected explicitly
PASS: malformed SFO magic is rejected safely
PASS: duplicate PARAM_SFO metadata entry is rejected safely
RESULT=PASS
```

### Alcance y límites

- Es una etapa de análisis y verificación de solo lectura.
- El parser acepta el formato PSF versión `0x00000101` y los tipos Integer, UTF-8 y UTF-8 Special usados por LibOrbisPkg.
- En esta etapa, `PARAM_SFO` debe estar sin cifrar. Si está cifrado, se rechaza con un error explícito.
- El extractor replica la serialización de LibOrbisPkg y comprueba en el fixture que coincide byte por byte con la entrada original.
- No firma, no verifica RSA, no escribe ni reconstruye PKG y no confirma instalabilidad de paquetes nuevos.
- No modifica ni integra el conversor de audio.
- La ejecución Android ARM64 debe completarse en el dispositivo antes de marcar esta etapa como cerrada allí.
