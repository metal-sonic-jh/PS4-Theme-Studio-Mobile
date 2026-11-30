# Validación — Etapa 3B.4.2

## Pruebas locales ejecutadas

Compilación con GCC y Clang usando C++17, `-O2 -Wall -Wextra -Werror`: ambas superadas.

Salida de ambos ejecutables:

```text
OK: transactional and idempotent PFS HMAC-SHA256 signing, dependency-ordered data and metadata signatures, header self-slot zeroing, exact signature verification and invalid-size destination preservation
DATA_SIGNATURES=3 FINAL_SIGNATURES=4 TOTAL_SIGNATURES=7 BLOCK_SIZE=65536
```

## Qué verifica el test

- Ensambla una imagen externa pequeña de prueba.
- Aplica HMAC-SHA256 con la clave PFS derivada del EKPFS y seed.
- Verifica independientemente cada slot HMAC contra los bytes de su bloque fuente.
- Comprueba el orden de los trabajos de datos y metadatos del plan criptográfico.
- Comprueba el tratamiento del slot HMAC de cabecera, que forma parte del rango autenticado.
- Repite el firmado y comprueba que el resultado sea idéntico (idempotencia).
- Rechaza un archivo de tamaño incorrecto y conserva intacto su contenido previo.

## Lo que NO demuestra

No demuestra compatibilidad final con PS4 ni con el binario real de LibOrbisPkg. Tampoco aplica AES-XTS ni genera un PKG. Antes de considerar el formato final deben validarse los campos, offsets, orden y convenciones de firma contra una versión concreta de LibOrbisPkg y, posteriormente, con una prueba de paquete completa.
