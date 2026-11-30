# Etapa 4.2K — PKG Builder Core (candidato estructural)

## Alcance

Esta etapa une el planificador de layout, la serialización de METAS/ENTRY_NAMES,
el cifrado de entradas, el escritor del BODY y la inserción del PFS externo.
Produce un **candidato estructural de depuración**, no un PKG instalable.

El header digest, la tabla de digests y la firma RSA fPKG permanecen sin
finalizar. No se debe instalar ni distribuir el archivo resultante.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_candidate_builder.h`
- `app/src/main/cpp/pkg_engine/pkg_candidate_builder.cpp`
- `tests/pkg_candidate_builder_selftest.cpp`
- `tests/run_pkg_candidate_builder_selftest.sh`

No se modifica CMake, JNI, interfaz Android ni el motor de audio.

## Ejecución en Android ARM64

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
OUT_DIR="$HOME/pkg_candidate_builder_4_2k"

CXX="$CXX" SYS="$SYS" OUT_DIR="$OUT_DIR" \
bash tests/run_pkg_candidate_builder_selftest.sh
```

## Resultado esperado

```text
PASS: structural PKG candidate assembled
PASS: header prefix and metadata layout emitted
PASS: encrypted and plaintext body payload pipeline executed
PASS: external PFS bytes preserved at planned offset
PASS: digest/signature area explicitly remains unfinalized
RESULT=PASS
```

El test usa el fixture de estructura del tema Metal Sonic y un PFS sintético
pequeño. No prueba compatibilidad de instalación en PS4 ni reemplaza la
validación de un PFS real.
