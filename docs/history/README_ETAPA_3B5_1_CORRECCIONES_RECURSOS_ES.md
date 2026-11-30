# Etapa 3B.5.1 — Integridad de recursos del PFS

## Correcciones

- El recorrido del proyecto ya no usa `skip_permission_denied`: un error de acceso debe detener la construcción, no producir un PFS incompleto.
- Los enlaces simbólicos se rechazan explícitamente para evitar que un recurso se omita o que el constructor lea fuera de la carpeta del tema.
- Tras copiar cada archivo, el motor comprueba que no haya bytes adicionales y que la lectura haya terminado correctamente. Si el archivo creció durante la construcción, la operación falla.
- El self-test integral ahora crea un `sound/bgm_home.at9` binario de prueba y verifica que los bytes exactos de audio, `theme.xml` y PNG se encuentren dentro del PFS interno.

## Resultado comprobado en host

Compilación C++17 con `-O2 -Wall -Wextra -Werror -fexceptions -frtti`: correcta.

Salida: `OK: theme project to inner PFS, PFSC wrapper, dependency-ordered HMAC and AES-XTS outer-PFS integration; invalid metadata rejection and output preservation`

Tamaños de la fixture ampliada:

- PFS interno: 983040 bytes
- PFSC: 1048576 bytes
- PFS externo: 1507328 bytes
- HMAC: OK
- AES-XTS: OK
- Inclusión de `theme.xml`, PNG y `sound/bgm_home.at9`: OK

## Aplicación en Android

Reemplaza los archivos del ZIP respetando las rutas. Después recompila el self-test ARM64 y ejecútalo desde `$HOME` (almacenamiento privado), siguiendo el comando de `README_ETAPA_3B5_INTEGRACION_PFS_EXTERNO_ES.md`. Si pasa, recompila `libthemepkg.so` con ABI 4 y ejecuta `./gradlew assembleDebug`. No reemplaces ni recompiles `libthemeaudio.so`: esta corrección no modifica el motor de audio.

## Límite

Esta corrección refuerza la integridad de recursos y la prueba de construcción. No demuestra por sí sola compatibilidad final del PFS con una PS4 ni genera todavía un PKG completo instalable. La validación final requiere comparar con un PFS de referencia conocido y completar el contenedor PKG.
