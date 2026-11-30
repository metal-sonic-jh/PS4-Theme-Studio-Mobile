# Etapa 4.2O — Inspector de proyectos reales de temas

## Objetivo

Añade una capa nativa de preflight de solo lectura para inventariar un proyecto estático real antes de convertir sus archivos en entradas GP4/PFS/PKG.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_project_source.h`
- `app/src/main/cpp/pkg_engine/pkg_project_source.cpp`
- `tests/pkg_project_source_selftest.cpp`
- `tests/run_pkg_project_source_selftest.sh`

## Validaciones

- `theme.xml` en la raíz.
- `sce_sys/param.sfo` con magic PSF `00 50 53 46`.
- `sce_sys/icon0.png` y `sce_sys/pic1.png` con firma PNG.
- Carpetas `texture/` y `sound/`.
- Fondos de inicio y funciones, aceptando nombres fuente o nombres PS4 canónicos.
- Rechazo de enlaces simbólicos.
- Exclusión de `project.json`, `imports/`, `.app-settings/`, `.git`, temporales y metadatos privados.
- Inventario ordenado y conteos de bytes para los recursos del proyecto y los archivos destinados al PFS interno.

## Importante

Esta etapa NO crea GP4, PFS ni PKG, no lee ni modifica audio, no valida semánticamente todos los campos SFO y no afirma compatibilidad de instalación. La validación semántica SFO y la creación GP4/PFS siguen en los módulos existentes del motor. Este inspector prepara y comprueba la entrada real para la siguiente etapa de integración.

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_project_source_selftest.sh
```

Resultado esperado: `RESULT=PASS`.
