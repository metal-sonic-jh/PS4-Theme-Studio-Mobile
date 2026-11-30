# Informe — Etapa 3B.2

## Resultado

Se añadió un modelo lógico independiente para el árbol de archivos del PFS externo.

Prueba local GCC: **superada** (`-std=c++17 -O2 -Wall -Wextra -Werror`).

La prueba verifica:
- Árbol mínimo externo `uroot/pfs_image.dat`.
- Directorio `uroot` y archivo `pfs_image.dat`.
- Tamaño del payload PFSC.
- Numeración lógica de inodos y relación padre/hijo.
- Enumeración ordenada de hijos.
- Lista plana de rutas ordenada.
- Rechazo de traversal, duplicados y colisiones.

## Importante

Este avance no es todavía una implementación binaria de `FlatPathTable` ni un PFS externo montable. No debe confundirse el modelo lógico `flat_paths` con la estructura serializada del formato PS4. Esa parte queda para la Etapa 3B.3, contrastando las estructuras y cálculos de LibOrbisPkg 0.5.

## Integración

No se tocó:
- `pkg_engine_core.cpp`
- `pkg_engine_core.h`
- `pkg_engine_jni.cpp`
- CMake/Gradle
- Convertidor de audio

Los tres archivos entregados son nuevos y se pueden copiar sin reemplazar nada.

> **Aclaración posterior (Etapa 3B.3.3):** `uroot/pfs_image.dat` es la ruta lógica del archivo dentro del filesystem. El algoritmo FPT de LibOrbisPkg calcula el hash antes de insertar `uroot` en la lista, por lo que hashea `/pfs_image.dat` (`0x7A61BFD3`). Esta precisión no cambia el modelo lógico del árbol; sí corrige el cálculo físico del FPT.
