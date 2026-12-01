# Corrección del preflight PKG — PS4 Theme Studio Mobile 1.00

## Alcance

Este parche corrige falsos rechazos en Q14/Q15 y mantiene las verificaciones estructurales necesarias para empaquetar temas estáticos. No cambia la generación GP4, el formato KVAG, el formato VAGp ni el codificador ATRAC9. En `pkg_engine_core.cpp` solo se condiciona la exigencia de la carpeta `sound/` al ajuste `homebgm-enable`.

## Cambios

- `sound/bgm_home.at9` y la carpeta `sound/` solo son obligatorios cuando `homebgm-enable` está en `True`. Cuando está en `False`, el tema puede usar el audio del sistema y no tiene que incluir música personalizada.
- El validador ATRAC9 acepta únicamente los cuatro perfiles estéreo permitidos para música de temas PS4: 72, 96, 120 y 144 kbps (máximo). Comprueba la configuración del códec, frecuencia, canales, byte rate, tamaño de superframe y alineación del bloque de datos.
- `texture/preview.png` ya no tiene que medir exactamente 1920×1080. Sigue pasando por las comprobaciones de firma PNG, estructura, CRC y límites de dimensión.
- Se admiten las entidades XML predefinidas (`amp`, `lt`, `gt`, `quot`, `apos`) y referencias numéricas decimales/hexadecimales. No se admiten DTD, declaraciones ENTITY, entidades desconocidas ni referencias de carácter inválidas.
- Las restricciones de dimensión de los recursos de textura se aplican a nombres de recursos conocidos, en lugar de imponerlas indiscriminadamente a cualquier PNG personalizado de `texture/content_icon/`.
- Se mantiene el tamaño de los fondos principales (1920×1080), `sce_sys/icon0.png` (512×512), `sce_sys/pic1.png` (1920×1080), iconos de función conocidos (128×128 / 152×152) e iconos de contenido reconocidos (512×512 / 660×660 para `_4k`).
- La validación del PFS interno también trata la música como recurso condicional.
- El error nativo del generador PKG se registra con la etiqueta Logcat `ThemeStudioPKG` y se muestra en el aviso de la aplicación, en vez de ocultarse detrás de un mensaje genérico.

## Pruebas ejecutadas

- `run_pkg_project_source_selftest.sh`: PASS, 22 comprobaciones.
- `run_pkg_project_payloads_selftest.sh`: PASS, 7 comprobaciones; se actualizó el self-test obsoleto para la API Q27 actual.
- `run_pkg_candidate_builder_selftest.sh`: PASS.
- `run_pkg_candidate_pipeline_selftest.sh`: PASS; 16 comprobaciones de digest, 0 fallos, 2 saltadas por diseño.
- Preflight Q15 con un proyecto de prueba basado en el caso Q14: PASS con `homebgm-enable=False`, sin `sound/`; `semantic_at9_bytes=0`.
- Compilación de sintaxis C++ de `theme_semantic_validator.cpp`, `pkg_project_source.cpp`, `pfs_inner_theme_validator.cpp` y `pkg_engine_core.cpp` con `g++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only`: PASS.
- Enlace de la lista de fuentes del motor Q27 como biblioteca compartida host x86-64: PASS.

## Lo que no pudo probarse en este entorno

Este entorno no dispone de Android SDK, Android NDK ni `android.jar`. Por tanto no se produjo un APK Android ni una biblioteca ARM64 nueva en esta sesión. Tampoco se instaló un PKG en una PS4. El archivo `libthemepkg.so` ARM64 preexistente se conserva sin reemplazarlo por la biblioteca host x86-64.

En AndroidIDE, con el NDK configurado según `BUILDING_ES.md`, ejecutar desde la raíz del proyecto:

```bash
chmod +x gradlew
./gradlew --no-daemon assembleDebug
```

La tarea Gradle `buildThemePkgNativeQ27` reconstruye `libthemepkg.so` para `arm64-v8a` a partir de las fuentes corregidas antes de empaquetar el APK.
