# PS4 Theme Studio Mobile — Etapa 4.2Q19
## Auditoría estructural independiente del candidato real Q11

### Objetivo
Auditar `Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg` sin reconstruirlo ni modificarlo. Reutiliza los módulos 4.2A, 4.2B y 4.2C ya presentes en el proyecto; añade únicamente una prueba independiente y su script.

### Comprobaciones
- Magic `7fCNT`, longitud, Content ID, DRM type `0x0F`, content type `0x1B`, content flags `0x0A000000`, `IRO_TAG=2` y flags PFS del perfil de tema.
- Tamaños declarados, offsets y límites de body/PFS.
- 12 entradas de metadata y 6 entradas SC; IDs únicos/ordenados, reservados en cero, alineación `0x10`, rangos y ausencia de solapamientos.
- METAS frente a la tabla de metadata; ENTRY_NAMES ASCII, NUL, offsets y terminadores.
- Conjunto cifrado esperado: `0x20`, `0x400`, `0x401`.
- Los 13 digest checks disponibles sin parámetros plaintext adicionales deben pasar; 5 checks conocidos quedan omitidos por el alcance del verificador 4.2B.
- Reconstrucción del body con los payloads extraídos del candidato y comparación byte a byte del body y del PKG completo.
- Comparación byte a byte del PFS dentro del candidato frente al PFS externo del proyecto (si se pasa como segundo argumento).
- Pruebas negativas: mutación del PFS, ICON0 y bytes reservados de metadata.
- Imprime el SHA-256 del candidato.

### Instalación
Extrae el ZIP en la raíz de `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA/`.
Añade únicamente:
- `tests/pkg_candidate_q19_audit.cpp`
- `tests/run_pkg_candidate_q19_audit.sh`
- este README

No modifica código de app, JNI, Kotlin, recursos, generador ni conversor de audio.

### Ejecución Android ARM64
Desde la raíz del proyecto en AndroidIDE:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme"
PKG="$HOME/Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg"
OUTER_PFS="$THEME_ROOT/GP4/Metal_sonic_theme_outer.pfs"

CXX="$CXX" SYS="$SYS" NDK="$NDK" \
  bash tests/run_pkg_candidate_q19_audit.sh "$PKG" "$OUTER_PFS"
```

El ejecutable temporal se guarda en `$HOME`. El PKG solo se lee; no se modifica. El segundo argumento se recomienda para comprobar el PFS real del proyecto.

### Resultado esperado

```text
PASS: PKG header, theme flags, IRO_TAG, metadata, reserved bytes, ranges and alignment
PASS: candidate external PFS matches the project source byte-for-byte
PASS: filename table offsets and NUL-terminated ASCII names
PASS: encrypted entries 0x20, 0x400 and 0x401 identified
PASS: all 12 generated metadata records match the candidate
PASS: ENTRY_NAMES table matches byte-for-byte
PASS: reconstructed body matches byte-for-byte
PASS: complete PKG remains byte-identical; header and external PFS are untouched
PASS: candidate PFS mutation is detected by digest verification
PASS: unencrypted body-entry mutation is detected by digest verification
PASS: non-zero metadata reserved byte is rejected
DIGEST_CHECKS_PASSED=13
DIGEST_CHECKS_FAILED=0
DIGEST_CHECKS_SKIPPED=5
RESULT=PASS
```

Los cinco `SKIP` corresponden a verificaciones que requieren datos plaintext adicionales o una rutina de firma RSA que no forma parte del verificador 4.2B. Q11 ya ejecutó por separado su etapa de finalización/verificación con los datos de contexto. Esta auditoría no sustituye esa etapa.

### Límites
- No genera ni modifica un PKG.
- No valida firma retail de Sony ni demuestra instalación en PS4.
- `RESULT=PASS` acredita la estructura y las verificaciones implementadas, no la compatibilidad final en consola.
- No modifica ni diagnostica el conversor de audio.
