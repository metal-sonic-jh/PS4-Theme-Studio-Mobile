# Etapa 3B.5 — Integración del PFS externo con el motor Android

## Resultado

Esta etapa conecta la cadena de construcción con el generador nativo del proyecto:

1. Regenera/valida `sce_sys/param.sfo` y valida el `CONTENT_ID`.
2. Construye el PFS interno desde la carpeta real del tema.
3. Envuelve el PFS interno en PFSC mediante streaming por bloques de 64 KiB.
4. Deriva EKPFS desde `CONTENT_ID`, el passcode de 32 ceros definido por el GP4 y el índice 1.
5. Construye el PFS externo, aplica HMAC-SHA256 en el orden de dependencias y después AES-XTS-128.
6. Publica los archivos intermedios dentro de `GP4/`.

El layout actual conserva la semilla PFS de 16 bytes a cero, igual que el constructor/layout que se ha validado en las etapas anteriores.

## Archivos modificados

- `app/src/main/cpp/pkg_engine/pkg_engine_core.h`
- `app/src/main/cpp/pkg_engine/pkg_engine_core.cpp`
- `app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp`
- `app/src/main/java/com/ps4theme/studio/NativePkgEngine.java`
- `app/src/main/java/com/ps4theme/studio/MainActivity.kt`

Nuevos:

- `tests/pkg_engine_outer_pfs_integration_selftest.cpp`
- `README_ETAPA_3B5_INTEGRACION_PFS_EXTERNO_ES.md`
- `CHANGELOG_ETAPA_3B5_ES.md`

ABI del motor: **4**. Debe recompilarse `libthemepkg.so` antes de generar el APK; el `.so` incluido en el ZIP base todavía es el binario anterior.

## Archivos generados por la aplicación

En `Download/Themes Files/<Tema>/GP4/`:

- `<Tema>_inner.pfs`
- `<Tema>_inner.pfsc`
- `<Tema>_outer.pfs`

La interfaz muestra **Construir PFS externo (prueba)**. El botón ejecuta toda la cadena desde los recursos del proyecto. Si ya existe un PFSC parcial con extensión `.partial`, el motor se detiene para no sobrescribir un temporal desconocido.

## Prueba ARM64 en Android

Ejecuta desde la raíz del proyecto. El comando compila una prueba integral separada; no modifica la biblioteca del conversor de audio.

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"; SYS="$NDK/sysroot"; export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"; "$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_core.cpp app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_tree.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_validate.cpp app/src/main/cpp/pkg_engine/pfs_external_file.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp tests/pkg_engine_outer_pfs_integration_selftest.cpp -lc++_shared -o pkg_engine_outer_pfs_stage3b5_test
```

Para ejecutarlo desde almacenamiento privado (el almacenamiento compartido puede ser `noexec`):

```bash
mkdir -p "$HOME/stage3b5_test"; cp pkg_engine_outer_pfs_stage3b5_test "$HOME/stage3b5_test/"; chmod 700 "$HOME/stage3b5_test/pkg_engine_outer_pfs_stage3b5_test"; TMPDIR="$HOME/stage3b5_test" "$HOME/stage3b5_test/pkg_engine_outer_pfs_stage3b5_test"
```

Salida de referencia:

```text
OK: theme project to inner PFS, PFSC wrapper, dependency-ordered HMAC and AES-XTS outer-PFS integration; invalid metadata rejection and output preservation
INNER_PFS_BYTES=983040 PFSC_BYTES=1048576 OUTER_PFS_BYTES=1507328 HMAC=yes AES_XTS=yes
```

## Recompilar la biblioteca JNI ARM64

Después de que la prueba integral pase, compila la biblioteca principal con ABI 4. Esta es una compilación separada del conversor de audio:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"; SYS="$NDK/sysroot"; export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"; mkdir -p app/src/main/jniLibs/arm64-v8a; "$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -fPIC -shared -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_core.cpp app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_tree.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_validate.cpp app/src/main/cpp/pkg_engine/pfs_external_file.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp -lc++_shared -o app/src/main/jniLibs/arm64-v8a/libthemepkg.so
```

Después ejecuta:

```bash
./gradlew assembleDebug
```

Instala el APK actualizado, abre el proyecto del tema y pulsa **Construir PFS externo (prueba)**. Los archivos aparecen en `GP4/`.

## Alcance y límites importantes

- El self-test integral se compiló y ejecutó en host C++17 con `-Wall -Wextra -Werror`; verifica además que `theme.xml`, una textura PNG y un recurso `sound/*.at9` estén realmente presentes en el PFS interno. También rechaza un Content ID inválido conservando la salida previa.
- La revisión 3B.5.1 rechaza enlaces simbólicos y errores de recorrido del proyecto, y detecta si un archivo cambia de tamaño mientras se copia al PFS. Esto evita omisiones silenciosas y recursos truncados.
- La función valida las fases de HMAC y AES-XTS del pipeline ya probado, pero esta etapa no integra ni genera el contenedor PKG completo.
- El PFS externo que se genera aquí es un **intermedio de desarrollo**. No lo instales en la PS4 ni lo presentes como PKG instalable.
- Todavía falta el constructor del contenedor PKG, sus entradas especiales de `sce_sys`, tablas/metadata del PKG y la validación comparativa con LibOrbisPkg/instalación en PS4.
- La semilla PFS cero y el passcode del GP4 se usan para mantener el perfil actual de prueba. La compatibilidad final debe comprobarse con una salida real de referencia, no solo con los self-tests.
- No se cambió ningún archivo del convertidor de audio ni `libthemeaudio.so`.
