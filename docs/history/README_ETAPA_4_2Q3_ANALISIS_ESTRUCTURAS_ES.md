# Etapa 4.2Q.3 — Análisis estructural de entradas especiales

Este parche añade un analizador de solo lectura para los seis archivos `*.plaintext.bin` extraídos en 4.2Q.1. No construye PKG, no modifica las entradas, no cifra ni firma RIF.

## Hallazgos confirmados con LibOrbisPkg 0.5 y el volcado de referencia

- `ENTRY_KEYS` (0x800): 32 bytes de SHA-256 del Content ID ASCII rellenado a 48 bytes, siete digests de 32 bytes y siete bloques RSA de 256 bytes. Cada digest de clave es `SHA256(derived_key) XOR derived_key`; las claves derivadas usan los índices 0..6 y el passcode. Los siete bloques RSA no se validan en esta fase.
- `IMAGE_KEY` (0x100): bloque RSA de 256 bytes generado desde EKPFS (índice 1) con el módulo fake/debug de LibOrbisPkg. Se trata como opaco aquí; la generación RSA determinista queda para una fase separada.
- `GENERAL_DIGESTS` (0x180, type 0x100): cabecera `D256 0100`, máscara `0x6E`, digest slots en orden Content, Game/PFS, Header, System, MajorParam y ParamSFO; el slot System y la cola reservada están a cero en esta referencia. Los valores se deben regenerar con el finalizador de digests, no copiar.
- `LICENSE_DAT` (0x400): RIF debug. Content ID en 0x20, tipo licencia 0x0200, DRM 0x000F, ContentType AC 0x001B. En esta referencia DiscKey (0x240..0x25F) es cero; SecretIv (0x260..0x26F) y el prefijo del Secret (0x270..) proceden de SHA-256(ContentID padded48). El bloque RIF tiene cifrado interno y firma debug; el analizador no verifica ni genera esa firma.
- `LICENSE_INFO` (0x200): Content ID en 0x00, entitlement de 16 bytes en 0x30, Unknown_40 en 0x40, ContentType en 0x44, Unknown_48 en 0x48 y Unknown_4C en 0x4C. La referencia usa entitlement vacío, tipo AC, y relleno cero.
- `PSRESERVED_DAT` (0x2000): la referencia está totalmente a cero; LibOrbisPkg también inicializa esta entrada con `new byte[0x2000]`.

## Seguridad / alcance

Los resultados describen el perfil debug/fPKG de referencia. La firma RIF debug y la firma determinista de cabecera fPKG no son firmas Sony retail. No reutilizar los bloques RSA, RIF o licencias de un tema diferente. No conectar aún estas salidas a `PkgCandidateBuildOptions`.

## Prueba Android ARM64

```bash
CXX="$CXX" SYS="$SYS" \
  bash tests/run_pkg_special_entry_layout_selftest.sh \
  "/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES"
```

La prueba espera la carpeta creada por el extractor 4.2Q.1 con los seis archivos `*.plaintext.bin`.
