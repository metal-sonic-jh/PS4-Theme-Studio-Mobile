# Etapa 4.2Q.12 — Validador criptográfico de la cadena PFS real

## Objetivo

Validar el PFS externo real de un tema PS4, descifrando AES-XTS y verificando las firmas HMAC-SHA256 de forma independiente. Después valida la cadena `outer PFS -> pfs_image.dat -> PFSC -> inner PFS`.

## Archivos

- `app/src/main/cpp/pkg_engine/pfs_real_project_validator.h`
- `app/src/main/cpp/pkg_engine/pfs_real_project_validator.cpp`
- `tests/pfs_real_project_validator_test.cpp`
- `tests/run_pkg_real_theme_pfs_chain_validation.sh`

El validador reutiliza los primitivos criptográficos y el plan de firmas ya existentes, pero verifica cada HMAC sobre los bytes descifrados y compara el bloque indicado. También normaliza únicamente los campos de firma para invocar el validador estructural byte-a-byte existente.

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"

THEME_GP4="/storage/emulated/0/Download/Themes Files/Metal sonic theme/GP4"
OUTER_PFS="$THEME_GP4/Metal_sonic_theme_outer.pfs" \
PFSC="$THEME_GP4/Metal_sonic_theme_inner.pfsc" \
INNER_PFS="$THEME_GP4/Metal_sonic_theme_inner.pfs" \
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_real_theme_pfs_chain_validation.sh
```

El ejecutable temporal se crea en `$HOME`, no en almacenamiento compartido.

## Alcance y límites

- Verifica AES-XTS, HMAC-SHA256, referencias de bloque, estructura externa, PFSC y coincidencia byte a byte con el PFS interno suministrado.
- El perfil actual admite el layout externo LibOrbisPkg 0.5 de cuatro inodes y un bloque indirecto; no es un parser universal de cualquier PFS.
- Esta etapa no construye ni certifica un PKG instalable, no verifica firma retail Sony y no sustituye la prueba final en PS4.
- No modifica el conversor de audio ni los módulos de UI.
