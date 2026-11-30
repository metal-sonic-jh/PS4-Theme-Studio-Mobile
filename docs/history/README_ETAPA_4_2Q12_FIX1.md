# Q12 FIX1 — Android NDK sysroot

Corrige el runner de Q12 para respetar `CXX`, `SYS` y `TARGET`, igual que los runners Android anteriores del proyecto. El fallo original (`cstdint` / `array` not found) ocurría porque el compilador se invocaba sin `--target` ni `--sysroot`; no era un error de los archivos PFS.

Aplicar este ZIP sobre la raíz del proyecto con `unzip -o ... -d .`. Luego exportar `NDK`, `SYS` y `CXX` y repetir el comando Q12 anterior. El runner usa `aarch64-unknown-linux-android24` por defecto, crea el ejecutable en `$HOME`, y configura `LD_LIBRARY_PATH` para las bibliotecas del NDK.
