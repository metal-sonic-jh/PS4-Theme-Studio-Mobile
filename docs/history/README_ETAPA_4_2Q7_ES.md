# Etapa 4.2Q.7 — Generador PSRESERVED_DAT

Este parche añade un generador determinista para la entrada especial `PSRESERVED_DAT` de los PKG AC/system-theme de referencia.

## Contrato
- Tamaño exacto: `0x2000` (8192) bytes.
- Contenido: todos los bytes en cero.
- Metadata de referencia observada: ID `0x409`, `FLAGS1=0x00000000`, `FLAGS2=0x0000`, sin cifrado externo.
- No altera PFS, digests, audio, JNI ni el constructor principal.

## Integración en el proyecto
Copia los archivos conservando sus rutas:
- `app/src/main/cpp/pkg_engine/pkg_psreserved_dat_generator.h`
- `app/src/main/cpp/pkg_engine/pkg_psreserved_dat_generator.cpp`
- `tests/pkg_psreserved_dat_generator_selftest.cpp`
- `tests/run_pkg_psreserved_dat_generator_selftest.sh`

## Prueba Android ARM64
Desde la raíz del proyecto, configura `CXX` como el `clang++` del NDK y `SYS` como su sysroot, como en las etapas anteriores. Ejecuta:

```bash
PS4_THEME_SPECIAL_DIR="/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES" \
CXX="$CXX" bash tests/run_pkg_psreserved_dat_generator_selftest.sh
```

El test compara el resultado byte por byte con `PSRESERVED_DAT.plaintext.bin` extraído de la referencia. Si no defines `PS4_THEME_SPECIAL_DIR`, ejecuta las comprobaciones estructurales y omite únicamente esa comparación.

## Límite
Esta etapa no construye ni finaliza un PKG instalable. `GENERAL_DIGESTS` depende del finalizador y las entradas cifradas deben pasar por el cifrado externo del cuerpo en el orden ya validado. La integración completa del conjunto especial se hará en una etapa posterior.
