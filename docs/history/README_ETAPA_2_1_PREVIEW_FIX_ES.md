# PS4 Theme Studio Mobile — Corrección Etapa 2.1

## Qué corrige

El PFS interno de Etapa 2 ya era legible y sus archivos coincidían, pero la comparación con el tema Metal Sonic que se instaló correctamente reveló que faltaba `texture/preview.png`.

Esta corrección actualiza únicamente `app/src/main/cpp/pkg_engine/pkg_engine_core.cpp`:

- Si `texture/preview.png` ya existe y tiene firma PNG válida, se conserva sin cambios.
- Si no existe, se crea una copia binaria del fondo de inicio (`texture/background/background_home.png` o `homescreen.png`).
- Si existe pero no es PNG válido, se detiene con un error claro.
- Tanto GP4 como PFS interno llaman a la misma preparación para que ambos describan el mismo conjunto de recursos.
- El archivo `preview.png` se añade al GP4 y al PFS interno; no se duplica si ya existe.

El fallback es deliberadamente una copia binaria: no recodifica ni degrada el fondo. En el proyecto probado, el fondo de inicio es un PNG 1920x1080 válido.

## Aplicación

1. Haz copia de seguridad del proyecto.
2. Fusiona la carpeta `app/` del ZIP con la carpeta `app/` del proyecto.
3. Reemplaza solo `app/src/main/cpp/pkg_engine/pkg_engine_core.cpp`.
4. Compila `libthemepkg.so` con el comando NDK que ya utilizas.
5. Ejecuta `./gradlew assembleDebug`.

No cambia Java/JNI, Kotlin, Gradle, PARAM.SFO, GP4 salvo la inclusión de preview, ni ningún archivo del convertidor ATRAC9.

## Prueba de host realizada

Compilado con:
`g++ -std=c++17 -O2 -Wall -Wextra -Werror`

En una copia del contenido extraído del PFS Metal Sonic se eliminó `texture/preview.png`; el motor generó el archivo de fallback, creó un GP4 con 16 archivos y un PFS interno de 6,881,280 bytes. Se verificó que `preview.png` es PNG válido 1920x1080 y aparece en el GP4.

La compilación ARM64 y la regeneración desde Android deben confirmarse en COTG.
