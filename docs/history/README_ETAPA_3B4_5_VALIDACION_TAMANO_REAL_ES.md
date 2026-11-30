# Etapa 3B.4.5 — Validación criptográfica a tamaño real

Esta etapa amplía `pfs_external_crypto_pipeline_selftest.cpp` para usar un PFSC con las dimensiones de referencia del tema Metal Sonic:

- PFS interno: 6,881,280 bytes (105 bloques de 64 KiB).
- PFSC completo: 6,946,816 bytes (cabecera PFSC de 64 KiB + PFS interno).
- Carga PFSC: 106 bloques externos.
- Referencias indirectas: 94.
- Imagen PFS externa: 7,405,568 bytes (113 bloques).

La prueba valida independientemente la imagen PFS en bytes crudos antes de firmarla, firma con HMAC-SHA256, ejecuta AES-XTS-128 y comprueba cabecera en claro, bloque reservado, sector cifrado, publicación y conservación de salida ante entrada inválida.

La prueba usa datos deterministas sintéticos del tamaño de Metal Sonic; no utiliza el PFSC real del tema. No demuestra por sí sola compatibilidad con PS4 ni crea un PKG instalable. Tampoco integra el pipeline con JNI/Android UI.

## Compilación host de referencia

La prueba se compila con C++17 y `-Wall -Wextra -Werror`, incluyendo `pfs_external_validate.cpp`, además de los módulos crypto/PFS usados por la etapa 3B.4.4.
