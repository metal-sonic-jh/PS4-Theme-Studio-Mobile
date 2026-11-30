# Etapa 3B.4.3 — Ejecución AES-XTS sobre archivo PFS externo

Esta etapa agrega `pfs_external_xts.h/.cpp` para aplicar AES-XTS-128 sobre un PFS externo ya firmado. Reutiliza `derive_pfs_xts_keys()`, `aes128_xts_crypt_sector()` y `make_pfs_external_crypto_plan()` del proyecto; no cambia la implementación AES ni los módulos de audio.

## Perfil aplicado

- Sector XTS: `0x1000` bytes (4096).
- Primer sector cifrado: `16`; el bloque de cabecera de 64 KiB permanece en claro.
- Se omite íntegramente el bloque vacío reservado `4` (sectores `64–79`).
- Cada sector usa su índice como tweak de 64 bits little-endian.
- Claves derivadas con `derive_pfs_xts_keys(ekpfs, layout.header.seed)`: primeros 16 bytes = tweak key; siguientes 16 = data key.
- El cifrado se hace después de HMAC. La operación no es idempotente: debe ejecutarse exactamente una vez sobre la imagen ya firmada.

## Seguridad de archivo y memoria

La imagen se copia a `<ruta>.xts-tmp` mediante un búfer de 64 KiB. Cada transformación usa un único búfer de 4 KiB. Solo después de procesar todos los sectores, hacer `flush` y comprobar el tamaño, el temporal sustituye al original con `rename`. Ante un error, el temporal se elimina y el original se conserva.

## Compilación Android ARM64

Desde la raíz del proyecto, ejecuta en una sola línea:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"; SYS="$NDK/sysroot"; export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"; "$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp tests/pfs_external_xts_selftest.cpp -lc++_shared -o pfs_xts_stage3b4_3_test
```

Copia el ejecutable a almacenamiento privado antes de ejecutarlo (el almacenamiento compartido suele estar montado con `noexec`):

```bash
mkdir -p "$HOME/stage3b4_3_test"; cp pfs_xts_stage3b4_3_test "$HOME/stage3b4_3_test/"; chmod 700 "$HOME/stage3b4_3_test/pfs_xts_stage3b4_3_test"; "$HOME/stage3b4_3_test/pfs_xts_stage3b4_3_test"
```

## Alcance de la prueba

El autotest crea una imagen pequeña, le aplica HMAC y después AES-XTS. Comprueba los 96 sectores planificados, descifra cada sector para comparar byte a byte con la imagen firmada previa, verifica que cabecera y bloque vacío no cambien y comprueba que un archivo con tamaño inválido sea rechazado sin alterar el destino.

**Limitación:** esta etapa valida el transformador y el flujo de archivo contra el plan de LibOrbisPkg; no demuestra por sí sola que el PFS final sea aceptado por el ejecutable real de LibOrbisPkg ni por una PS4. Todavía no genera el PKG completo ni conecta esta fase al JNI/UI. No instalar una imagen de autotest en la consola.
