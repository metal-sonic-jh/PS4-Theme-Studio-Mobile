# Etapa 4.2Q.5 — Generador plaintext de LICENSE_INFO

Este módulo genera exclusivamente el payload plaintext de 0x200 bytes para paquetes PS4 AC/system-theme.

- Content ID ASCII: 36 bytes, seguido de 12 NUL.
- Entitlement: 16 bytes en 0x30; si no se proporciona, se escriben 16 ceros.
- Campos BE32 en 0x40, 0x44, 0x48 y 0x4C: 0, 0x1B (AC), 0 y 1.
- Resto del bloque hasta 0x200: ceros.
- No cifra la entrada; el cifrado metadata-bound sigue siendo responsabilidad del body writer existente.
- No genera LICENSE_DAT ni firma RIF.

Prueba Android ARM64:

```bash
CXX="$CXX" SYS="$SYS" \
  bash tests/run_pkg_license_info_generator_selftest.sh \
  "/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES"
```
