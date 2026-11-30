# Etapa 4.2Q.6 — Generador LICENSE_DAT (RIF debug)

## Objetivo

Generar desde cero el payload plaintext `LICENSE_DAT` de 0x400 bytes para los PKG AC/temas estáticos de PS4. El generador se mantiene aislado: no cambia JNI, Kotlin, Gradle, CMake, interfaz, conversión de audio, `GENERAL_DIGESTS`, ni el cifrado externo de entradas del PKG.

## Implementación reproducida

La estructura y el orden de operaciones se contrastaron con LibOrbisPkg 0.5 (`maxton/LibOrbisPkg`, commit `643477263b2644e0803e0f58b8726ea4e3f3b7d4`):

- RIF de 0x400 bytes; Content ID de 36 bytes y padding NUL hasta 48.
- `LicenseType=0x0200` (Debug_0), `DrmType=0x000F` (PS4), `ContentType=0x001B` (AC).
- `PSN ID=0`, `StartTime=1364222275`, `EndTime=0x7FFFFFFFFFFFFFFF`.
- `SecretIV = SHA256(ContentID padded to 48)[0..15]`.
- `Secret` plaintext de 144 bytes: hash[16..31] en el primer bloque; `EntitlementKey` opcional de 16 bytes en offset `0x70`.
- AES-128-CBC, sin padding, sobre los 144 bytes de `Secret`, con la clave RIF debug pública de LibOrbisPkg.
- Firma PKCS#1 v1.5 SHA-256 de los primeros 0x300 bytes mediante el `DebugRifKeyset` público de LibOrbisPkg.

## Importante: perfil y límites

Este generador reproduce el **perfil debug/fPKG de LibOrbisPkg**. No crea licencias retail, no utiliza claves privadas retail de Sony y no acredita autenticidad Sony. La firma resultante es la firma debug conocida de LibOrbisPkg. La entrada externa del PKG seguirá cifrándose posteriormente con el mecanismo de claves ligado a metadata de las etapas 4.2D–4.2F; no confundir ese cifrado exterior con el AES interno de `Secret`.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_license_dat_generator.h`
- `app/src/main/cpp/pkg_engine/pkg_license_dat_generator.cpp`
- `tests/pkg_license_dat_generator_selftest.cpp`
- `tests/run_pkg_license_dat_generator_selftest.sh`

La implementación reutiliza `pkg_engine_crypto.h/.cpp` ya existentes en el proyecto para SHA-256 y AES-128. No agrega dependencias externas.

## Prueba en Android / Code on the Go

Aplicar el ZIP sobre la raíz del proyecto 0.3.2, conservando los archivos existentes. En la terminal del proyecto:

```bash
CXX="$CXX" SYS="$SYS" \
  bash tests/run_pkg_license_dat_generator_selftest.sh \
  "/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES"
```

La prueba lee `LICENSE_DAT.plaintext.bin` del directorio de referencia y exige igualdad byte por byte de los 1024 bytes, lo que incluye el cifrado AES y la firma RSA debug. También prueba la serialización del entitlement, los campos RIF y el rechazo de entradas inválidas.

## Estado

Prueba host C++17: PASS, con coincidencia byte a byte frente al `LICENSE_DAT.plaintext.bin` real de referencia. Falta que el usuario ejecute el mismo self-test con el NDK ARM64 en Android. Todavía no está integrado en el ensamblador del PKG ni probado en PS4.
