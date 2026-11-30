# Validación — Etapa 3B.4.2.1

- [x] Revisión de la implementación de referencia `OpenOrbis/LibOrbisPkg/LibOrbisPkg/PFS/PFSBuilder.cs`.
- [x] Confirmación de referencia de 36 bytes: HMAC de 32 bytes + índice de bloque de 4 bytes.
- [x] Confirmación de escritura little-endian del índice de bloque.
- [x] Escritura del índice de bloque en cada slot de firma.
- [x] Limpieza de los 36 bytes del slot HMAC propio del encabezado antes de calcular su digest.
- [x] Self-test independiente verifica digest y número de bloque de cada firma.
- [x] GCC host: `-std=c++17 -O2 -Wall -Wextra -Werror` compiló sin errores.
- [x] Self-test host completado con 7 referencias firmadas.
- [ ] Compilación y ejecución Android ARM64 por el usuario.

Importante: esta corrección demuestra la estructura de las referencias HMAC conforme al código de referencia. No demuestra todavía que el PFS completo sea aceptado por una PS4. AES-XTS aún no se ha aplicado al archivo en el pipeline.
