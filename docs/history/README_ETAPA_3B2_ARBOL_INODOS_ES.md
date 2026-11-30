# PS4 Theme Studio Mobile — Etapa 3B.2
## Modelo del árbol externo, inodos lógicos y lista de rutas

Esta etapa añade un modelo **en memoria** del árbol del PFS externo. No modifica archivos existentes y no conecta todavía el árbol con `pkg_engine_core.cpp`, JNI, Gradle ni el motor de audio.

### Archivos nuevos

- `app/src/main/cpp/pkg_engine/pfs_external_tree.h`
- `app/src/main/cpp/pkg_engine/pfs_external_tree.cpp`
- `tests/pfs_external_tree_selftest.cpp`

### Qué hace

- Construye directorios padre automáticamente a partir de rutas relativas.
- Asigna identificadores de inodo lógicos deterministas (raíz = 1; los siguientes nodos siguen el orden de inserción).
- Guarda enlaces al inodo padre y los índices de hijos.
- Mantiene una lista plana de rutas ordenada por nombre ASCII.
- Ordena los hijos de cada directorio cuando se solicitan.
- Rechaza rutas absolutas, `.` / `..`, componentes vacíos, separadores Windows, bytes no ASCII, nombres demasiado largos, duplicados y colisiones archivo/directorio.
- Proporciona `build_outer_pfs_tree(pfsc_size)`, que modela la ruta externa `/uroot/pfs_image.dat` con el tamaño del contenedor PFSC.

### Límite deliberado de esta etapa

**No serializa todavía** `DinodeS32`, bloques `uroot`, `flat_path_table` binaria ni el superbloque. Tampoco decide offsets físicos, FPT records, firmas o cifrado. La lista `flat_paths` es una representación lógica ordenada, no se debe escribir directamente como si ya fuera el formato binario de LibOrbisPkg.

Esta separación evita fijar offsets o reglas de FPT sin haber portado y contrastado el algoritmo exacto de `FlatPathTable` y `PfsBuilder`.

**Aclaración añadida en Etapa 3B.3.3 — ruta lógica frente al hash FPT:** `/uroot/pfs_image.dat` es la ruta lógica del archivo dentro del filesystem. Sin embargo, LibOrbisPkg calcula el FPT antes de insertar el nodo raíz `uroot` en su lista de nodos. Por eso, al calcular `FullPath()` del archivo raíz-hijo para el FPT, el texto hasheado es `/pfs_image.dat`, cuyo hash correcto es `0x7A61BFD3`. Son representaciones de etapas distintas; el modelo lógico del árbol no cambia.

### Prueba en Android ARM64

Desde la raíz del proyecto, con `$NDK` y `$SYS` configurados:

```bash
"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -Iapp/src/main/cpp/pkg_engine \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pfs_external_tree.cpp \
  tests/pfs_external_tree_selftest.cpp \
  -lc++_shared \
  -o pfs_tree_stage3b2_test
```

Ejecutar desde el directorio privado de Termux/COTG para evitar `Permission denied` en `Download`:

```bash
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p "$HOME/stage3b2_test"
cp pfs_tree_stage3b2_test "$HOME/stage3b2_test/"
chmod 700 "$HOME/stage3b2_test/pfs_tree_stage3b2_test"
"$HOME/stage3b2_test/pfs_tree_stage3b2_test"
```

Salida esperada:

```text
OK: outer /uroot/pfs_image.dat tree, inode assignment, parent links, sorted children, flat path list, traversal and collision validation
OUTER_NODE_COUNT=3 OUTER_FLAT_PATH_COUNT=2 PFSC_PAYLOAD_SIZE=123456
```

### Validación local realizada

Compilado y ejecutado en host con:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -I app/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pfs_external_tree.cpp \
  tests/pfs_external_tree_selftest.cpp \
  -o pfs_tree_stage3b2_test
./pfs_tree_stage3b2_test
```

Resultado: OK. La prueba cubre el árbol externo mínimo, el archivo PFSC, asignación de inodos, enlaces padre/hijo, rutas planas, ordenamiento, traversal y colisiones.

### Evolución posterior

Las subetapas 3B.3.1 a 3B.3.3 portaron el layout de bloques, inodos físicos, directorios, FPT, bloques de datos y referencias simples; la 3B.3.3 corrigió los detalles encontrados en la comparación con LibOrbisPkg y añadió un lector independiente de bytes crudos. La imagen aún no se valida ejecutando LibOrbisPkg, no contiene firmas HMAC ni cifrado AES-XTS y no debe instalarse en PS4.
