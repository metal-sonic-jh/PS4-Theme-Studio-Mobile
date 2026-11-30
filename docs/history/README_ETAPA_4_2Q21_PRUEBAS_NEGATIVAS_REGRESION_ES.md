# Etapa 4.2Q21 — Pruebas negativas y regresión del digest gate

Q21 agrega una prueba de regresión de solo lectura para el candidato Q11. Usa las funciones introducidas por Q20; no modifica el PKG ni cambia el pipeline de producción.

## Qué valida

1. **Control positivo:** el candidato y el `sce_sys/param.sfo` real deben superar el gate Q20 con exactamente 16 comprobaciones PASS, 0 FAIL y 2 SKIP.
2. **SFO válido de otro proyecto:** cambia `CATEGORY` de `ac` a `gc` conservando el formato SFO. La lectura debe seguir siendo válida, pero los digests del PKG deben rechazar la metadata distinta.
3. **PFS alterado:** cambia un byte dentro de la imagen PFS en memoria. La estructura debe seguir siendo legible y al menos una comprobación de digest debe fallar.
4. **SFO no canónico:** altera un byte final sin cambiar el tamaño. El preflight de serialización byte por byte debe rechazarlo.

Todas las mutaciones ocurren únicamente en vectores de memoria. Los archivos de entrada permanecen intactos.

## Aplicación

Extrae el ZIP en la raíz de `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`, reemplazando solo si Android pregunta por los dos archivos de prueba nuevos. Q21 depende de los archivos Q20 ya instalados:

- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.cpp`
- `app/src/main/cpp/pkg_engine/pkg_sfo_digest_input.h`

## Ejecución Android ARM64

```bash
cd /storage/emulated/0/Download/PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA

export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"

PKG="$HOME/Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg"
SFO="/storage/emulated/0/Download/Themes Files/Metal sonic theme/sce_sys/param.sfo"

CXX="$CXX" SYS="$SYS" NDK="$NDK" \
bash tests/run_pkg_candidate_q21_regression.sh "$PKG" "$SFO"
```

## Resultado esperado

```text
PASS: baseline Q20 digest gate (16 PASS / 0 FAIL / 2 SKIP)
PASS: different valid project SFO is rejected by digest verification
PASS: one-byte PFS mutation is detected
PASS: noncanonical SFO serialization is rejected
REGRESSION_CHECKS_PASSED=4 REGRESSION_CHECKS_FAILED=0
RESULT=PASS
```

## Límites

- Q21 no verifica firma RSA ni descifra entradas cifradas.
- Q21 no demuestra que el PKG sea instalable ni que tenga una firma retail Sony.
- No cambia ni vuelve a compilar el conversor de audio.
- El candidato de entrada debe ser el mismo candidato Q11 validado por Q20, no un PKG histórico distinto.
