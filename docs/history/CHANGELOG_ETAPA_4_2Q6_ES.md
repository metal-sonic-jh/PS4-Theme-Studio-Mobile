# Changelog — Etapa 4.2Q.6

- Añadido generador independiente de `LICENSE_DAT` RIF debug de 0x400 bytes.
- Implementados SHA-256 de Content ID, AES-128-CBC interno del Secret y firma RSA-2048 PKCS#1 v1.5 SHA-256 con CRT.
- Reproducción host byte por byte del payload real de referencia, incluidos los 256 bytes de firma.
- Añadidas pruebas para estructura, padding, IV, Secret, entitlement y entradas inválidas.
- Sin cambios a audio, UI, JNI, Kotlin, Gradle, CMake ni PFS.
- No genera ni verifica firmas retail Sony.
