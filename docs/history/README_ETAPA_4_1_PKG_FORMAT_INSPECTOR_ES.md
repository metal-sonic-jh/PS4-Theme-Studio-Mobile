# Etapa 4.1 — Base de formato PKG nativo

## Objetivo

Crear una capa C++ independiente para inspeccionar el contenedor PKG antes de implementar su escritura. Se usa el PKG Metal Sonic que ya fue generado con LibOrbisPkg y probado por el usuario en PS4 como vector de referencia.

## Incluye

- Lectura de la cabecera fija `0x5A0` y validación de magic `0x7F CNT`.
- Lectura big-endian de Content ID, tipo de contenido, `IRO_TAG`, tabla de entradas y offsets PFS.
- Lectura de entradas metadata de 0x20 bytes.
- Comprobación de límites contra el tamaño físico del archivo para tabla, entradas y PFS.
- Comprobación de presencia de `PARAM_SFO`, `ICON0_PNG`, `PIC1_PNG` y PFS externo.
- Self-test contra el PKG de referencia Metal Sonic.

## Límite deliberado

Esta subetapa es solo lectura/inspección. No genera PKG, no firma, no cifra, no altera la salida de LibOrbisPkg y no se debe presentar como compilador nativo terminado. La escritura de entradas, digests, firmas de depuración, claves y ensamblaje final se desarrollará en las subetapas siguientes.

## Prueba host

Desde la raíz del proyecto:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Iapp/src/main/cpp/pkg_engine app/src/main/cpp/pkg_engine/pkg_container_format.cpp tests/pkg_container_format_selftest.cpp -o pkg_container_format_selftest
./pkg_container_format_selftest /ruta/al/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg
```

La prueba espera el Content ID `UP0001-MSJH00000_00-METALSONICTHEME0`, `content_type=0x1B` e `IRO_TAG=2` del vector de referencia de esta fase.
