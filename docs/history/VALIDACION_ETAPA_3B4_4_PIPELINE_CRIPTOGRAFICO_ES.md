# Validación — Etapa 3B.4.4

## Pruebas ejecutadas en el entorno de desarrollo

Compilación estricta con GCC y Clang:

- `-std=c++17 -O2 -Wall -Wextra -Werror`
- Resultado: ambas compilaciones finalizaron correctamente.

Ejecución del nuevo `pfs_external_crypto_pipeline_selftest`:

```text
OK: integrated PFSC streaming, dependency-ordered PFS HMAC signing, AES-XTS encryption, plaintext header preservation, reserved empty-block exclusion, atomic final publication and invalid-input destination preservation
PFSC_BYTES=131072 OUTER_BYTES=524288 EMPTY_BLOCK=4 HMAC=yes AES_XTS=yes
```

## Qué demuestra

- La nueva función enlaza la construcción streaming, el firmado HMAC y el cifrado XTS.
- El orden de llamadas es HMAC antes de AES-XTS.
- Los primeros 64 KiB no son modificados por XTS.
- El bloque reservado `emptyBlock` no es cifrado.
- Un PFSC inválido se rechaza y no reemplaza un destino preexistente.

## Pendiente

La prueba todavía debe ejecutarse en el Android ARM64 del usuario. También falta integrar esta API en JNI/PKG y verificar un PKG real con LibOrbisPkg y PS4. Por tanto, esta validación no certifica aún compatibilidad de instalación en consola.
