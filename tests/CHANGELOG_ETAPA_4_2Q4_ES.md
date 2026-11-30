# Cambios 4.2Q.4
- Añadido generador plaintext de ENTRY_KEYS e IMAGE_KEY.
- RSA modular 2048 implementado con limbs uint32_t, sin dependencia de OpenSSL/Boost.
- RSA padding determinista y MT19937 replican LibOrbisPkg.
- Self-test byte-a-byte contra las dos entradas de referencia.
- Sin cambios al conversor de audio ni a los módulos de construcción existentes.
