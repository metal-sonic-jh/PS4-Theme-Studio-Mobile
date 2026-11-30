# Etapa 4.2P — Cargador de payloads reales del proyecto

## Objetivo

Convertir el inventario validado por 4.2O en una instantánea binaria segura para el constructor PKG. Esta etapa no crea un PKG ni vuelve a construir el PFS: recibe el PFS externo ya generado por la integración 3B.5.

## Recursos cargados

- `sce_sys/param.sfo` → entrada PKG PARAM_SFO (0x1000).
- `sce_sys/icon0.png` → entrada PKG ICON0_PNG (0x1200).
- `sce_sys/pic1.png` → entrada PKG PIC1_PNG (0x1006).
- PFS externo ya construido → imagen PFS del contenedor PKG.

`theme.xml`, `texture/` y `sound/` permanecen dentro del PFS interno/externo; no se duplican como entradas sueltas del PKG.

## Seguridad y límites

- Repite el preflight 4.2O antes de leer.
- Verifica que los tamaños no hayan cambiado desde el inventario.
- Rechaza enlaces simbólicos y archivos no regulares.
- Limita tamaños individuales y el tamaño máximo del PFS externo.
- Si cualquier lectura falla, descarta la instantánea completa.
- No modifica archivos del proyecto ni el conversor de audio.

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
CXX="$NDK/bin/clang++"
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_project_payloads_selftest.sh
```

Salida esperada: cuatro verificaciones PASS y `RESULT=PASS`.

## Alcance

Esta etapa prepara los bytes reales, pero todavía no ensambla `PkgCandidateBuildOptions`, no genera entradas internas especiales del PKG ni invoca el pipeline 4.2N. Esas tareas quedan para 4.2Q, después de validar tamaños/flags y contenido de las entradas especiales contra referencias reales.
