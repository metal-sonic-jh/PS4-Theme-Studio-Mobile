# CHANGELOG 4.2Q.5

- Añadido `pkg_license_info_generator.h/.cpp`.
- Añadido self-test contra `LICENSE_INFO.plaintext.bin` extraído del PKG real.
- Verifica serialización exacta, entitlement opcional, campos AC y validación de longitudes.
- No toca JNI, Kotlin, Gradle, CMake, UI, PFS, digest finalizer, ni el conversor de audio.
