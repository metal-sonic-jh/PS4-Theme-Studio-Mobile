# Etapa 3B.4.4 — Integración del pipeline criptográfico

- Se agregó `build_signed_encrypted_outer_pfs_image_from_file()`.
- Se conectó el flujo PFSC → PFS externo streaming → HMAC-SHA256 → AES-XTS-128.
- Se agregó publicación final desde staging para evitar dejar un destino parcial si falla una fase.
- Se añadieron indicadores `hmac_signed` y `aes_xts_encrypted` al resultado.
- Se añadió `pfs_external_crypto_pipeline_selftest.cpp`.
- Pruebas locales GCC y Clang aprobadas.
- Pendiente: ejecutar la prueba en Android ARM64, conectar JNI/PKG y probar un PKG real en PS4.
- Los archivos del conversor de audio permanecen sin cambios.
