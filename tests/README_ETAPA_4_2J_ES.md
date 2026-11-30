# Etapa 4.2J — Validador integral de PKG (solo lectura)

Esta etapa añade `run_pkg_integrated_validation.sh`, un orquestador que compila y ejecuta los módulos y self-tests existentes del motor PKG. No reemplaza módulos anteriores ni modifica JNI, Kotlin, UI, CMakeLists.txt ni el conversor de audio.

## Cobertura

- Inspección de cabecera, metadata y componentes de tema.
- Validación profunda de registros, rangos, alineación, bytes reservados, ENTRY_NAMES y reconstrucción byte por byte del body.
- Digests del header, PFS, body, tabla de digests, entradas SC y digests generales.
- Extracción y serialización de PARAM_SFO, major-param y content digest.
- Descifrado de las tres entradas cifradas de la referencia, comparación de SHA-256 plaintext independientes y regeneración ciphertext byte por byte.
- Reproducción determinista de firma fPKG del encabezado.
- Inspección y reproducción de firma en PKG adicionales.

La validación de firma es una comprobación de reproducción del formato debug/fPKG de LibOrbisPkg, no autenticación Sony ni firma retail. El validador no modifica los PKG ni genera nuevos.

## Android ARM64 (Code on the Go / AndroidIDE)

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
OUT_DIR="$HOME/pkg_integrated_validation_4_2j"
chmod 700 tests/run_pkg_integrated_validation.sh
CXX="$CXX" SYS="$SYS" OUT_DIR="$OUT_DIR" \
  tests/run_pkg_integrated_validation.sh \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg" \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_REBUILT_DEBUG.pkg" \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_REBUILT_DEBUG_V2.pkg"
```

La primera ruta es la referencia principal para las pruebas profundas 4.2G/4.2H/4.2F. Las rutas adicionales se usan para comprobar la reproducción de la firma determinista; la inspección completa de componentes y las pruebas profundas se ejecutan sobre la referencia principal. Ajusta las rutas si los archivos están en otra carpeta.

Resultado final esperado: `INTEGRATED_VALIDATION=PASS`.
