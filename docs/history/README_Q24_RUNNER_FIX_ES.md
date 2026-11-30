# Q24 — Corrección del runner Android

Este parche corrige el script de ejecución Q24. El runner anterior recibía `CXX`, pero no utilizaba `SYS` ni configuraba el target Android; por eso Clang podía compilar sin localizar los headers de libc++ (`<cstdint>`).

El runner actualizado, cuando `SYS` está definido, añade el target `aarch64-linux-android24`, el sysroot, `-stdlib=libc++` y el directorio de headers C++ del NDK. Si no se define `SYS`, conserva el modo de compilación nativo para pruebas de escritorio.

## Aplicación

Extrae este parche en la raíz del proyecto y permite sobrescribir el runner existente.

## Comprobación de entorno

```bash
printf 'CXX=%s\nSYS=%s\nNDK=%s\n' "$CXX" "$SYS" "$NDK"
ls "$SYS/usr/include/c++/v1/cstdint"
```

## Ejecución

Sustituye la ruta de ejemplo por la ruta real del PKG:

```bash
PKG="/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
CXX="$CXX" SYS="$SYS" NDK="$NDK" \\
  bash tests/run_pkg_system_entry_reference_audit_q24.sh "$PKG"
```

No uses literalmente `/ruta/al/...`; era solo un marcador de ejemplo.
