# Etapa 4.2Q.10 — Pipeline final de candidato con entradas especiales

## Requisito

Aplicar primero 4.2Q.4–4.2Q.9. Este parche es incremental; no reemplaza ni modifica el conversor de audio.

## Qué integra

`build_finalize_verify_theme_pkg_candidate_with_special_entries()` ejecuta en orden:

1. Validación y ensamblado de las seis entradas especiales.
2. Activación de los bits de perfil requeridos en `GENERAL_DIGESTS` (los valores de digest siguen siendo calculados por el finalizador).
3. Construcción del candidato y cifrado metadata-aware de `IMAGE_KEY`, `LICENSE_DAT` y `LICENSE_INFO`.
4. Finalización de los digests PKG/PFS/SFO/entradas/SC y `GENERAL_DIGESTS`.
5. Digest de cabecera y reproducción determinista de los bytes de firma fPKG.
6. Verificación independiente de digests y cabecera.

La API reutiliza el pipeline 4.2N existente, no duplica su implementación. La salida es un candidato debug/fPKG con integridad de formato verificada; la reproducción determinista no equivale a firma privada Sony ni demuestra autenticidad retail o instalación en PS4.

## Prueba Android ARM64

Extrae este ZIP sobre la raíz del proyecto (con Q.4–Q.9 ya aplicadas). Los archivos se colocan en sus carpetas reales: `app/src/main/cpp/pkg_engine/` y `tests/`.

Desde la raíz del proyecto:

```bash
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_special_candidate_pipeline_selftest.sh
```

El script se encuentra en `tests/run_pkg_special_candidate_pipeline_selftest.sh`. El test usa un PFS de fixture de 0x20000 bytes (el finalizador exige al menos 0x10000), verifica los tres payloads cifrados tras descifrarlos, revisa `GENERAL_DIGESTS`, verifica digests/cabecera y comprueba detección de manipulación.
