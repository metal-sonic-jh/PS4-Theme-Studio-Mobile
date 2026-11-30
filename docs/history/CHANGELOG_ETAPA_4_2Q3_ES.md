# Cambios 4.2Q.3
- Añadido analizador estructural read-only para seis entradas especiales.
- Verifica estructura ENTRY_KEYS y sus siete digests derivados para Content ID/passcode de referencia.
- Verifica offsets/campos RIF, LICENSE_INFO, GENERAL_DIGESTS y PSRESERVED_DAT.
- IMAGE_KEY permanece opaco y no se genera ni valida RSA en esta etapa.
- Sin cambios en JNI, Kotlin, Gradle, CMake, UI ni conversor de audio.
- No genera ni finaliza PKG.
