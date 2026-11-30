# Etapa 4.2M — Finalizador de cabecera fPKG

## Alcance

Añade la operación de escritura que faltaba en el módulo 4.2I. Sobre un buffer PKG completo:

1. Calcula SHA-256 de `[0, 0xFE0)` y lo almacena en `0xFE0`.
2. Calcula SHA-256 de `[0, 0x1000)` incluyendo el digest anterior.
3. Reproduce los 256 bytes RSA deterministas de LibOrbisPkg 0.5 y los almacena en `0x1000`.
4. Vuelve a ejecutar el verificador 4.2I para comprobar el resultado.

Esto reproduce el formato de firma determinista fPKG/debug; NO firma con una clave privada Sony, NO autentica un paquete retail y NO demuestra por sí solo que el PKG sea instalable.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_header_signature.h`
- `app/src/main/cpp/pkg_engine/pkg_header_signature.cpp`
- `tests/pkg_header_signature_finalize_selftest.cpp`
- `tests/run_pkg_header_signature_finalize_selftest.sh`

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
PKG="/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_header_signature_finalize_selftest.sh "$PKG"
```

El test comprueba reproducción byte-identical del PKG de referencia, idempotencia, regeneración después de modificar un byte de cabecera y rechazo de buffers truncados. No modifica el PKG de referencia en disco.
