# Etapa 4.2Q.1 — extracción de entradas especiales desde PKG de referencia

Esta herramienta inspecciona un PKG real de tema y extrae las seis entradas que el constructor todavía no puede sintetizar con seguridad: `KEYS`, `IMAGE_KEY`, `GENERAL_DIGESTS`, `LICENSE_DAT`, `LICENSE_INFO` y `PSRESERVED_DAT`.

- Comprueba cabecera, tabla METAS, rangos del body, IDs, flags y tamaños conocidos del perfil System Theme.
- Conserva los bytes en disco (`*.ondisk.bin`).
- Para entradas cifradas, descifra con AES-CBC y la metadata exacta del registro (`*.plaintext.bin`). Usa passcode de 32 ceros por defecto, correspondiente a la referencia debug usada en el proyecto.
- Genera `SPECIAL_ENTRIES_REPORT.txt` con offsets, flags y SHA-256 de cada representación.
- No modifica el PKG original, no crea PKG candidato, no cambia el proyecto ni integra JNI/CMake/Java.

## Self-test en Android ARM64

```bash
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_special_entry_reference_selftest.sh
```

## Extraer la referencia real en Android

Conserva el PKG de referencia que ya instalaste en PS4 y ejecuta desde la raíz del proyecto:

```bash
CXX="$CXX" SYS="$SYS" bash tests/run_pkg_special_entry_dump.sh \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg" \
  "/storage/emulated/0/Download/PS4_THEME_SPECIAL_ENTRIES"
```

La carpeta `PS4_THEME_SPECIAL_ENTRIES` contendrá doce archivos binarios (representación original y plaintext de cada entrada) y el reporte. No compartas ni reemplaces el PKG instalado; el proceso solo lo lee.

Importante: la extracción de bytes no significa que todas las entradas puedan reutilizarse directamente en un PKG nuevo. En 4.2Q.2 se analizarán sus estructuras, dependencias y campos que deban regenerarse para cada tema. En particular, `IMAGE_KEY`, `LICENSE_*` y los bloques de digest requieren tratamiento específico. El conversor de audio queda intacto.
