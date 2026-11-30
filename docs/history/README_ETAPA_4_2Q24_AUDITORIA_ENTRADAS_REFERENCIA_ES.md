# Etapa 4.2 — Q24: auditoría de entradas especiales de un PKG de referencia

Q24 añade un auditor de solo lectura para las cinco entradas especiales del perfil de tema. Comprueba la cabecera PKG, tabla de metadatos, rangos del cuerpo, IDs únicos, flags y tamaños. No extrae ni imprime bytes de claves, image-key o licencias.

## Hallazgos del PKG de referencia Metal Sonic analizado

- `0x10` ENTRY_KEYS: 0x800 bytes, no cifrado por los flags de metadatos.
- `0x20` IMAGE_KEY: 0x100 bytes, flags `0xE0000000 / 0x00003000` (cifrado).
- `0x400` LICENSE_DAT: 0x400 bytes, flags `0x80000000 / 0x00003000` (cifrado).
- `0x401` LICENSE_INFO: 0x200 bytes, flags `0x80000000 / 0x00002000` (cifrado).
- `0x409` PS_RESERVED_DAT: 0x2000 bytes, sin flags de cifrado; los bytes del PKG de referencia son todos cero.

La entrada `ENTRY_KEYS` es material propio del PKG y no debe copiarse sin más a otro Content ID. Los tres payloads cifrados no se deben importar como plaintext. El bloque `PS_RESERVED_DAT` cero es una observación de este perfil de referencia, no una afirmación de que todos los PKG deban usarlo.

## Ejecutar en Android ARM64

```bash
CXX="$CXX" SYS="$SYS" NDK="$NDK" \
bash tests/run_pkg_system_entry_reference_audit_q24.sh "/ruta/al/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

## Límites

Q24 audita estructura y clasifica datos; no autentica firma RSA, no acredita origen retail Sony, no recupera claves, no descifra licencias y no genera entradas válidas para un PKG nuevo. El resultado PASS no significa que un PKG generado se pueda instalar.
