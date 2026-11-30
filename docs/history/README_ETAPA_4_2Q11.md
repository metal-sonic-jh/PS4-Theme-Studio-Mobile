# PS4 Theme Studio Mobile — Etapa 4.2Q.11

## Integración de un proyecto estático real con el pipeline PKG

Este parche agrega un adaptador de motor que toma:
- la carpeta real del tema (`theme.xml`, `sce_sys/`, `sound/`, `texture/`),
- el `outer.pfs` ya construido,
- Content ID y passcode del perfil debug,

y ejecuta el pipeline existente Q9/Q10 con los seis payloads especiales, los tres archivos externos (`param.sfo`, `icon0.png`, `pic1.png`), digest finalization, header finalization y verificadores independientes.

El adaptador extrae los digest inputs desde un candidato estructural usando el parser SFO ya existente. Al final verifica que el rango PFS dentro del PKG final sea idéntico byte por byte al `outer.pfs` de entrada.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_real_theme_project_pipeline.h`
- `app/src/main/cpp/pkg_engine/pkg_real_theme_project_pipeline.cpp`
- `tests/pkg_real_theme_project_pipeline_test.cpp`
- `tests/run_pkg_real_theme_project_pipeline_test.sh`

## Requisitos previos

Este parche es incremental. Requiere las etapas Q9, Q10 y las APIs del cargador de proyecto/SFO ya aplicadas al árbol de fuentes. No reemplaza archivos del conversor de audio.

## Ejecución en Android ARM64

Desde la raíz del proyecto en Termux/AndroidIDE, con `CXX` y `SYS` definidos como en las pruebas anteriores:

```bash
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
OUTER_PFS="/storage/emulated/0/Download/Themes Files/Metal sonic theme/GP4/Metal_sonic_theme_outer.pfs" \
OUTPUT_PKG="$HOME/Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg" \
bash tests/run_pkg_real_theme_project_pipeline_test.sh
```

El runner compila el test ARM64, ejecuta el pipeline con el proyecto real y guarda el candidato en `$HOME`, evitando problemas de permisos de ejecución/escritura del almacenamiento compartido.

Si el PFS externo tiene otro nombre o ubicación, cambia únicamente `OUTER_PFS`.

## Resultado esperado

```text
PASS real project preflight
PASS real PARAM.SFO/ICON0/PIC1 and external PFS loaded
PASS real PARAM.SFO parsed and MajorParam generated
PASS complete special-entry candidate pipeline
PASS independent digest and header verifiers
PASS outer PFS preserved byte-for-byte
DIGEST_CHECKS_FAILED=0
RESULT=PASS
```

## Alcance y advertencias

- El runner genera un candidato fPKG debug, no un PKG retail firmado por Sony.
- La firma determinista reproducida por LibOrbisPkg no demuestra autenticidad retail.
- Esta etapa verifica que el PFS externo se incorpora intacto; no reconstruye ni revalida internamente el sistema de archivos PFS.
- Un `RESULT=PASS` no garantiza por sí solo que la PS4 vaya a instalar el paquete. Se requiere inspección adicional y prueba real en consola.
- No modifica ni recompila el conversor de audio.
