# Q26 — tamaños variables de PARAM.SFO, ICON0_PNG y PIC1_PNG

Parche incremental preparado sobre `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA(2).zip`.

## Qué corrige

Los tamaños `0x4A4` (PARAM.SFO), `0x58579` (ICON0_PNG) y `0xDD9BA` (PIC1_PNG) del perfil de referencia MIMI son valores de fixture, no restricciones válidas para todos los temas. Q26 actualiza los campos `data_size` de esas tres entradas con el tamaño en bytes del archivo real del proyecto antes de planificar el PKG.

Se aplica tanto a:

- `build_finalize_verify_real_theme_project_pkg(...)`, la ruta de proyecto real con entradas especiales.
- `build_finalize_verify_theme_pkg_candidate_from_real_project(...)`, la ruta alternativa de proyecto real.

Las comprobaciones estrictas posteriores se mantienen: el payload debe seguir coincidiendo exactamente con el tamaño declarado en METAS, las entradas deben ser únicas, no vacías y caber en el límite de 32 bits, y los digests se calculan/validan con los datos reales del proyecto. No se cambian los tamaños fijos de las seis entradas especiales (KEYS, IMAGE_KEY, GENERAL_DIGESTS, LICENSE_DAT, LICENSE_INFO y PSRESERVED_DAT).

## Otras comprobaciones incluidas

- Los PNG de `sce_sys` siguen requiriendo `icon0.png` 512×512 y `pic1.png` 1920×1080; se permite variar su peso en bytes.
- Se refuerzan los tamaños de los nueve iconos editables de funciones: base 128×128 y variante `_glow` 152×152.
- El validador ATRAC9 ya no lee los campos de la extensión del códec si el chunk `fmt ` no contiene los 52 bytes que necesita; ahora rechaza el chunk truncado de forma segura.
- Se corrigen las dependencias de varios scripts de pruebas y se quitan expectativas de contadores que estaban ligadas a un único tema de referencia.
- La prueba del constructor real permite proporcionar `CONTENT_ID` y `PASSCODE` mediante variables de entorno.

## Archivos que no se modifican

No se modifica el conversor de audio ni sus fuentes (`themeaudio`, KVAG/IMA SSI, encoder ATRAC9). Tampoco se modifican los recursos del tema del usuario.

## Importante sobre el alcance de esta versión fuente

La frase del error coincide con el guard original de `pkg_real_theme_project_pipeline.cpp`: `ICON0_PNG size does not match the selected system-theme metadata profile`. Q26 elimina esa comparación incorrecta por tamaño exacto y sustituye la referencia MIMI por el tamaño real del archivo del proyecto. Sin embargo, en este ZIP base `app/src/main/cpp/CMakeLists.txt` compila únicamente `themeaudio`, y `NativePkgEngine.java` expone SFO, GP4, PFS interno y PFS externo, pero no el constructor completo de PKG. Por tanto, **no se debe asumir que `./gradlew assembleDebug` incorpora automáticamente `pkg_real_theme_project_pipeline.cpp` a `libthemepkg.so`**. Q26 sí compila y prueba la ruta de candidato mediante los runners nativos; para que el APK refleje el arreglo, el proceso que construye `libthemepkg.so` o ejecuta el constructor PKG debe incluir esta fuente corregida. El ZIP contiene un `libthemepkg.so` precompilado, así que no se modifica ni se reemplaza a ciegas.

## Pruebas realizadas

Compiladas con Clang del entorno de trabajo usando `-std=c++17 -O2 -Wall -Wextra -Werror`; las pruebas siguientes terminaron con `RESULT=PASS`:

- `run_pkg_project_source_selftest.sh`
- `run_pkg_candidate_builder_selftest.sh`
- `run_pkg_candidate_digest_finalizer_selftest.sh`
- `run_pkg_body_encryption_integration_selftest.sh`
- `run_pkg_special_candidate_pipeline_selftest.sh`
- `run_pkg_candidate_pipeline_project_gate_selftest.sh`
- `run_pkg_candidate_q22_real_project_sfo_gate_selftest.sh`
- `run_pkg_candidate_real_project_pipeline_selftest.sh`
- `run_pkg_real_theme_project_pipeline_test.sh`

Las pruebas de integración de proyecto real usaron un proyecto sintético válido cuyos archivos PARAM.SFO/ICON0/PIC1 tienen tamaños distintos a los del fixture MIMI. Verificaron los tamaños METAS reales, 16 verificaciones de digest exitosas, cero fallos y conservación byte por byte del PFS externo. Dos verificaciones se marcaron como omitidas por el alcance conocido del perfil. Ese PKG sintético usa una imagen PFS de prueba: **no es un paquete para instalar en PS4**.

La revisión host no sustituye una compilación ARM64 con el NDK del teléfono. Los comandos para repetir las pruebas usando el NDK Android están en el mensaje que acompaña al parche.
