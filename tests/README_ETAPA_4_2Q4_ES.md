# Etapa 4.2Q.4 — Generador ENTRY_KEYS / IMAGE_KEY

Añade un generador C++ autónomo para los payloads plaintext de `ENTRY_KEYS` (2048 bytes) e `IMAGE_KEY` (256 bytes), siguiendo el algoritmo de LibOrbisPkg 0.5. Incluye derivación de las siete claves, digests XOR, relleno determinista RSA con MT19937 y operación RSA-2048 pública con exponente 65537.

El generador solo crea payloads plaintext. El cifrado AES de las entradas continúa siendo responsabilidad del pipeline existente `pkg_body_writer` / `pkg_entry_encryption`, con los metadatos finales. No toca JNI, CMake, Kotlin, Gradle, UI ni el conversor de audio.

Perfil de compatibilidad: debug/fPKG. No genera firma retail Sony.

Prueba de referencia: `bash tests/run_pkg_special_entry_generator_selftest.sh /ruta/PS4_THEME_SPECIAL_ENTRIES`. Debe comparar los dos payloads contra `KEYS.plaintext.bin` e `IMAGE_KEY.plaintext.bin` extraídos del PKG real.
