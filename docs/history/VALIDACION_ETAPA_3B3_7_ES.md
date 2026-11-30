# Validación — Etapa 3B.3.7

## Implementación

Se añadieron tres archivos nuevos para ofrecer una sola API de flujo:

`build_outer_pfs_image_from_file(output_path, input_pfsc_path)`.

La función mide el archivo PFSC, calcula el layout, invoca la ruta de lectura/escritura por bloques de la etapa 3B.3.6 y comprueba que el archivo publicado tenga el tamaño exacto previsto.

## Pruebas ejecutadas en el entorno de desarrollo

Compilación GCC:

```text
OK: integrated PFSC-file-to-outer-PFS pipeline, automatic layout planning, bounded 64 KiB streaming, exact output-size verification, byte-for-byte reference match, direct and single-indirect layouts, missing/invalid source rejection and destination preservation
BLOCK_SIZE=65536 SMALL_PFSC_BYTES=131072 METAL_PFSC_BLOCKS=106 METAL_PFSC_BYTES=6946816 WORKING_BUFFER_BYTES=65536
```

Compilación Clang: mismo resultado.

## Regresión de etapas anteriores

También se recompilaron y ejecutaron con GCC las pruebas de:

- Criptografía: SHA-256, HMAC-SHA256, AES-128 NIST, AES-XTS roundtrip y derivación de claves.
- Estructuras PFS.
- Árbol e inodos.
- Planificador físico.
- Ensamblador binario en memoria.
- Validador independiente de bytes crudos.
- Escritura de archivo.
- Escritura por bloques desde vector.
- Lectura PFSC desde archivo y escritura externa por bloques.

Todas finalizaron con `OK`.

## Alcance de esta validación

Esto confirma compilación y consistencia de los módulos de desarrollo, no que el PFS sea final/instalable. El validador independiente existente verifica bytes crudos frente al layout de referencia derivado del análisis de LibOrbisPkg, pero todavía no se ha ejecutado el binario oficial de LibOrbisPkg contra un artefacto final firmado y cifrado.

No se realizaron cambios en conversor de audio, JNI, Gradle ni `pkg_engine_core`.
