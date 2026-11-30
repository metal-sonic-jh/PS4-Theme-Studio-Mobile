# Changelog Q12

- Añadido validador de cadena PFS real.
- Descifra sectores AES-XTS usando Content ID, passcode y seed del PFS.
- Verifica las firmas HMAC-SHA256 de todos los trabajos del plan y los índices de bloque.
- Comprueba estructura externa, extracción exacta de PFSC, tabla de offsets y reconstrucción exacta del PFS interno.
- Añadido runner C++17 portable para host y Android ARM64.
- No se modificó el conversor de audio.
