# Validación técnica — Etapa 2 PFS interno

Se construyó una imagen PFS interna con la función C++ `build_theme_inner_pfs` usando el proyecto Metal Sonic de prueba.

| Métrica | PFS de referencia | PFS nativo |
|---|---:|---:|
| Versión PFS | 1 | 1 |
| Magic | 20130315 | 20130315 |
| Tamaño de bloque | 65,536 | 65,536 |
| Modo | 0x0008 | 0x0008 |
| Inodos | 24 | 24 |
| Bloques de datos | 95 | 95 |
| Bloques de inodos | 1 | 1 |
| Tamaño de archivo | 6,175,413 | 6,225,920 |
| Archivos tras extracción | 15 | 15 |

La imagen de referencia del CLI termina con una longitud no múltiplo de 64 KiB; la salida nativa se reserva al tamaño completo de los 95 bloques calculados, lista para encapsularse como imagen interna en la etapa de PFS externo.

La extracción nativa se completó correctamente. Los conjuntos de rutas fueron idénticos y no se encontró ningún desajuste SHA-256 entre los 15 archivos extraídos.

Compilaciones host:
- `pkg_engine_core.cpp`: C++17, `-Wall -Wextra -Werror` — OK.
- `pkg_engine_jni.cpp`: JNI host, `-Wall -Wextra -Werror` — OK.

No se ha afirmado una compilación ARM64 ni una prueba de APK en Android desde este entorno; esa comprobación corresponde a ejecutar el comando NDK desde COTG en el teléfono.
