# Etapa 4.2Q20 — Validación de digests con PARAM.SFO original del proyecto

## Objetivo

Q19 deja omitidos los digests generales de `PARAM.SFO`, `MajorParam` y `ContentDigest` porque el candidato Q11 almacena la entrada `PARAM_SFO` cifrada. Q20 añade una ruta de solo lectura que toma `sce_sys/param.sfo` directamente del proyecto (antes del cifrado), reproduce la serialización compatible con LibOrbisPkg, exige igualdad byte por byte y entrega esos bytes/cadena al verificador Q19.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.h` — declara `build_param_sfo_digest_inputs_from_plaintext()`.
- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp` — implementa la lectura lógica, serialización y cadena MajorParam desde el SFO original.
- `tests/pkg_candidate_q20_sfo_digest.cpp` — compara los digests generales contra el candidato.
- `tests/run_pkg_candidate_q20_sfo_digest.sh` — compilador/runner Android ARM64 o host.

El patch no modifica el PKG, no cifra ni descifra entradas, no firma paquetes, no toca el PFS ni el conversor de audio.

## Aplicación

Extraer el ZIP en la raíz del proyecto 0.3.2, conservando las rutas.

## Ejecución en Android ARM64

```bash
cd /storage/emulated/0/Download/PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA

export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"

PKG="$HOME/Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg"
SFO="/storage/emulated/0/Download/Themes Files/Metal sonic theme/sce_sys/param.sfo"

CXX="$CXX" SYS="$SYS" NDK="$NDK" \
  bash tests/run_pkg_candidate_q20_sfo_digest.sh "$PKG" "$SFO"
```

Si el candidato está en otra ubicación, cambia únicamente `PKG`. Si el SFO del proyecto está en otra ubicación, cambia `SFO`.

## Resultado esperado si el candidato fue construido con ese mismo SFO

```text
PASS: project plaintext PARAM.SFO parses and reserializes byte-for-byte
PASS: General param.sfo digest
PASS: General major-param digest
PASS: General content digest
DIGEST_CHECKS_PASSED=16 DIGEST_CHECKS_FAILED=0 DIGEST_CHECKS_SKIPPED=2
PASS: ParamDigest, MajorParamDigest and ContentDigest verified from project source SFO
RESULT=PASS
```

Los dos `SKIP` restantes son intencionales: firma RSA del encabezado y plaintext de otras entradas cifradas. Q20 no autentica ni firma el PKG.

## Nota de compatibilidad importante

El SFO fuente debe ser exactamente el mismo que se usó al construir el candidato. Un SFO válido de otro PKG/versión puede pasar el parser y MajorParam, pero fallará `General param.sfo digest`; eso es un rechazo correcto, no un fallo del parser. No uses un PKG de referencia distinto para sustituir el candidato Q11.

## Alcance de validación de esta entrega

La compilación host con `-std=c++17 -O2 -Wall -Wextra -Werror` se completó. La prueba con el PKG histórico de referencia confirmó la serialización byte a byte, la cadena MajorParam y ContentDigest, pero `ParamDigest` no coincidió porque el SFO de ese fixture no es el SFO exacto con el que se creó dicho PKG. Por tanto, el PASS integral 16/0/2 queda pendiente de ejecutar en Android contra `Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg` y el SFO fuente correspondiente.
