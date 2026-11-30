# Etapa 4.2Q.8 — Ensamblador de las seis entradas especiales

Este parche agrega un ensamblador que produce seis `PkgBodyPayload` en el orden de IDs usado por el perfil system-theme de LibOrbisPkg:

| ID | Entrada | Tamaño |
|---:|---|---:|
| `0x10` | KEYS / ENTRY_KEYS | `0x800` |
| `0x20` | IMAGE_KEY | `0x100` |
| `0x80` | GENERAL_DIGESTS | `0x180` |
| `0x400` | LICENSE_DAT | `0x400` |
| `0x401` | LICENSE_INFO | `0x200` |
| `0x409` | PSRESERVED_DAT | `0x2000` |

**Importante:** el ensamblador devuelve plaintext. No cifra directamente. Al pasarlo a `write_theme_pkg_body_with_encryption`, el escritor existente debe cifrar según los flags de metadata las entradas `0x20`, `0x400` y `0x401`. No aplicar cifrado dos veces.

`GENERAL_DIGESTS` se entrega como 384 bytes en cero porque sus campos dependen de los hashes del candidato completo. El `pkg_candidate_digest_finalizer` debe escribir esos campos en la fase de finalización posterior al armado del candidato. No sustituirlo por los bytes de referencia.

## Dependencias

Aplicar previamente los parches 4.2Q.4, 4.2Q.5, 4.2Q.6 y 4.2Q.7, que aportan los cuatro generadores invocados. El árbol base 0.3.2 contiene `pkg_container_writer.h` y las constantes de IDs.

## Prueba Android ARM64

```bash
CXX="$CXX" SYS="$SYS" \
PS4_THEME_SPECIAL_DIR="/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES" \
bash tests/run_pkg_special_entries_assembler_selftest.sh
```

El test compara KEYS, IMAGE_KEY, LICENSE_DAT, LICENSE_INFO y PSRESERVED_DAT byte por byte contra los plaintext extraídos del PKG de referencia; GENERAL_DIGESTS comprueba tamaño y placeholder cero, no igualdad con la referencia porque se calcula para cada PKG.

Esta etapa integra generación de payloads, pero todavía no conecta el ensamblador al flujo JNI/UI ni declara un PKG instalable. La firma determinista fPKG tampoco equivale a firma retail de Sony.
