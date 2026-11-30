# Etapa 4.2L — Finalización de digests del candidato PKG

## Alcance

Esta etapa añade la escritura de los campos SHA-256 del candidato estructural 4.2K:

- PFS image digest y PFS signed-range digest.
- GENERAL_DIGESTS: ContentDigest, GameDigest, HeaderDigest, MajorParamDigest y ParamDigest.
- Digests por entrada (sobre bytes almacenados; ciphertext para entradas cifradas).
- Hash de la tabla DIGESTS, hash del BODY y ambos SC_ENTRIES hashes.
- Header digest en 0xFE0, al final de la secuencia de digest fields.

La región RSA desde 0x1000 permanece intacta. Esta etapa NO crea la firma fPKG y NO produce por sí sola un PKG instalable.

## Prueba Android ARM64

Extraer el patch en la raíz del proyecto y ejecutar:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
OUT_DIR="$HOME/pkg_candidate_digest_finalizer_4_2l"
CXX="$CXX" SYS="$SYS" OUT_DIR="$OUT_DIR" \
  bash tests/run_pkg_candidate_digest_finalizer_selftest.sh
```

El self-test construye un candidato con PFS sintético de 0x20000 bytes, finaliza sus digests y lo vuelve a pasar por el verificador integrado. Incluye detección de mutación. No prueba PFS externo real, firma RSA ni instalación en PS4.

## Inputs obligatorios

El caller debe proporcionar el PARAM_SFO serializado exacto y el string ASCII exacto de `CreateMajorParamString()`. No se intenta inferirlos ni reconstruirlos desde datos incompletos.
