# PS4 Theme Studio Mobile — Etapa 4.2Q22
## Integración obligatoria del digest de PARAM.SFO en el pipeline de candidato

### Objetivo

Q22 elimina la dependencia de un `MajorParam` proporcionado manualmente por quien llama al pipeline de proyecto real. Antes de iniciar el constructor del PKG, el pipeline ahora:

1. Conserva Q15/Q14 como primera barrera de validación del proyecto.
2. Conserva Q17/Q18 para mapear los bytes reales de `sce_sys/param.sfo`, `sce_sys/icon0.png`, `sce_sys/pic1.png` y el PFS externo.
3. Toma el `param.sfo` plaintext del payload real ya mapeado.
4. Ejecuta `build_param_sfo_digest_inputs_from_plaintext()` de Q20.
5. Reproduce la serialización compatible con LibOrbisPkg y exige igualdad byte por byte con el archivo fuente.
6. Deriva automáticamente `MajorParam` desde el mismo SFO.
7. Usa exclusivamente esos valores derivados para finalizar y verificar los digests del candidato.
8. Rechaza el proyecto antes de iniciar el constructor si el SFO es inválido o no canónico.

Los valores `DigestInputs` que entregue el llamador se conservan en la firma pública por compatibilidad de código, pero el overload `..._from_real_project()` ya no confía en sus campos SFO.

### Archivos del parche

- `app/src/main/cpp/pkg_engine/pkg_candidate_pipeline.h`
- `app/src/main/cpp/pkg_engine/pkg_candidate_pipeline.cpp`
- `tests/pkg_candidate_q22_real_project_sfo_gate_selftest.cpp`
- `tests/run_pkg_candidate_q22_real_project_sfo_gate_selftest.sh`

El código reutiliza los archivos Q17/Q18 y Q20 que ya deben estar instalados en el proyecto. No reemplaza ni modifica el conversor de audio.

### Aplicación

Extrae el ZIP sobre la raíz de `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`, conservando las carpetas y reemplazando los dos archivos `pkg_candidate_pipeline`.

### Prueba en Android ARM64

Desde la raíz del proyecto:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"

THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
CXX="$CXX" SYS="$SYS" NDK="$NDK" \
bash tests/run_pkg_candidate_q22_real_project_sfo_gate_selftest.sh
```

Si el tema está en otra carpeta, cambia solamente `THEME_ROOT`.

### Resultado esperado

```text
PASS Q15/Q14 source preflight remains mandatory
PASS Q17 real PARAM.SFO, ICON0.PNG and PIC1.PNG replace placeholders
PASS Q22 derives PARAM.SFO and MajorParam digest inputs from the project
PASS Q22 ignores stale caller-supplied SFO digest inputs
PASS candidate digest and deterministic fPKG header stages verify
DIGEST_CHECKS_PASSED=16
DIGEST_CHECKS_FAILED=0
DIGEST_CHECKS_SKIPPED=2
PASS Q22 rejects noncanonical project PARAM.SFO before candidate builder
RESULT=PASS
```

### Validación realizada durante la preparación

Compilación host con `g++ -std=c++17 -O2 -Wall -Wextra -Werror` y ejecución integral contra el proyecto Metal Sonic real:

- 16 checks de digest aprobados.
- 0 checks fallidos.
- 2 checks omitidos deliberadamente (firma RSA de retail y plaintext de entradas cifradas).
- Los valores SFO obsoletos inyectados por el llamador fueron ignorados.
- Un SFO no canónico fue rechazado antes de iniciar el constructor; el buffer de salida quedó vacío.
- Resultado: `RESULT=PASS`.

La ejecución host no sustituye la prueba Android ARM64 del usuario.

### Alcance y limitaciones

- Q22 valida el pipeline nativo de construcción de candidatos (`build_finalize_verify_theme_pkg_candidate_from_real_project`). No afirma que este pipeline ya esté conectado al botón de generación de la APK: esa integración JNI/UI es una tarea posterior.
- Los payloads especiales del sistema (KEYS, IMAGE_KEY, LICENSE_DAT, LICENSE_INFO y PS_RESERVED_DAT) siguen siendo proporcionados por el llamador; este parche no los convierte en datos definitivos ni acredita un PKG instalable.
- La reproducción de firma fPKG no equivale a una firma retail oficial de Sony.
- No se afirma instalación ni autenticidad retail en PS4.
