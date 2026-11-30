# Etapa 4.2Q15 — Integración obligatoria del preflight semántico

Q15 conecta la validación semántica Q14 con `inspect_theme_project_source`, el preflight nativo que inventaría los archivos de un proyecto real antes de construir GP4/PFS/PKG.

## Comportamiento
- Un proyecto solo se acepta si pasa el inventario previo y Q14.
- Los errores Q14 se propagan como rechazo del preflight; no se inicia una construcción.
- El informe del preflight expone `semantic_validation_passed`, contadores PNG y tamaño AT9.
- La validación es de solo lectura; no modifica recursos ni el conversor de audio.
- No construye ni firma un PKG y no implica compatibilidad de instalación en PS4.

## Aplicar
Extraer el ZIP en la raíz del proyecto, conservando las rutas.

## Ejecutar en Android ARM64
```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_project_source_semantic_gate.sh
```

## Resultado esperado con el proyecto Metal Sonic validado en Q14
`RESULT=PASS`, con 15 PNG, 687 chunks PNG y el AT9 inventariado. El número de archivos y bytes del proyecto se calcula desde el directorio real, no se fija.
