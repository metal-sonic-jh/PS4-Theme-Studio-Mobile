# Etapa 4.2Q18 — Integración de payloads reales al candidate pipeline

Q18 conecta el mapeador Q17 con el pipeline de candidato Q16.

## Qué hace

1. Ejecuta el preflight de inventario Q15 y la validación semántica Q14.
2. Ejecuta el mapeador Q17, que vuelve a comprobar el proyecto antes de leer sus recursos.
3. Sustituye los payloads de prueba de `PARAM.SFO` (`0x1000`), `ICON0.PNG` (`0x1200`) y `PIC1.PNG` (`0x1006`) por los bytes exactos del proyecto.
4. Sustituye el PFS externo de prueba por el `*_outer.pfs` real del proyecto.
5. Conserva los payloads especiales que entrega el llamador (`KEYS`, `IMAGE_KEY`, `LICENSE_DAT`, `LICENSE_INFO` y `PS_RESERVED_DAT`); el cifrado existente continúa procesándolos según los metadatos.
6. Reemplaza `DigestInputs.param_sfo_plain` por el PARAM.SFO real. El llamador debe proporcionar el `major_param_string` exacto de LibOrbisPkg para ese SFO.
7. Rechaza IDs duplicados, metadatos ausentes y tamaños que no coinciden antes de iniciar el constructor.
8. Ejecuta finalización de digests, finalización determinista de cabecera fPKG y verificación independiente.

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"

THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_candidate_real_project_pipeline_selftest.sh
```

El test usa como `major_param_string` predeterminado el valor validado para el tema Metal Sonic de referencia:

```text
ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000
```

Si el `PARAM.SFO` del proyecto tiene otros valores en `ATTRIBUTE`, `CATEGORY`, `FORMAT` o `PUBTOOLVER`, pasa el valor exacto mediante `MAJOR_PARAM_STRING` al ejecutar el script.

## Alcance y limitaciones

- El test demuestra que los tres recursos reales y el PFS externo real llegan byte por byte al candidato, y que la estructura/digests/cabecera se verifican.
- Los payloads especiales siguen siendo proporcionados por el llamador. El selftest utiliza fixtures deterministas para esos payloads; por eso un `RESULT=PASS` de Q18 **no demuestra todavía** que esos datos especiales sean los definitivos de un PKG instalable.
- La reproducción determinista de la cabecera fPKG no es una firma retail Sony.
- No se afirma instalación en PS4. El siguiente trabajo debe integrar y validar los payloads especiales reales y luego auditar el PKG completo antes de una prueba de instalación.
- No modifica ni recompila el conversor de audio.
