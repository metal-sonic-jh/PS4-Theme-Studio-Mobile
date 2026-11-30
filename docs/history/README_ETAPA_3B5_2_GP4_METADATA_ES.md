# Etapa 3B.5.2 — Entradas de metadatos GP4 (PIC1_PNG / ICON0_PNG)

Este parche se aplica sobre el proyecto 0.3.2 con la corrección PFS 3B.5.1 ya integrada.

## Cambios

- Antes de generar GP4, la app asegura `sce_sys/pic1.png` (1920×1080) y `sce_sys/icon0.png` (512×512).
- Si ya existen con las dimensiones correctas, se conservan.
- Si faltan, se generan desde `texture/preview.png` o el fondo de inicio disponible. Es un fallback automático; más adelante se puede añadir selección manual de ambas imágenes.
- El generador nativo rechaza GP4 si falta cualquiera de las dos imágenes o si no tiene cabecera PNG.
- Los dos archivos quedan enumerados como `sce_sys/pic1.png` y `sce_sys/icon0.png` en el GP4. Son entradas especiales del PKG y no se incorporan al PFS interno.
- El self-test comprueba ambas entradas y verifica que un GP4 anterior se conserve si falta PIC1_PNG.
- No se modifica el conversor de audio ni `libthemeaudio.so`.

## Aplicación

Extrae el ZIP sobre la raíz del proyecto `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`, conservando las rutas y permitiendo reemplazar los tres archivos.

## Compilación ARM64 del self-test PFS + GP4

Desde la raíz del proyecto, en AndroidIDE/Code on the Go:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_core.cpp app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_tree.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_validate.cpp app/src/main/cpp/pkg_engine/pfs_external_file.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp tests/pkg_engine_outer_pfs_integration_selftest.cpp -lc++_shared -o pkg_engine_outer_pfs_stage3b5_test
mkdir -p "$HOME/stage3b5_test"
cp pkg_engine_outer_pfs_stage3b5_test "$HOME/stage3b5_test/"
chmod 700 "$HOME/stage3b5_test/pkg_engine_outer_pfs_stage3b5_test"
TMPDIR="$HOME/stage3b5_test" "$HOME/stage3b5_test/pkg_engine_outer_pfs_stage3b5_test"
```

Resultado esperado: línea `OK:` y valores `HMAC=yes AES_XTS=yes`. El test incluye comprobación de GP4 PIC1/ICON0.

## Recompilar la biblioteca JNI

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p app/src/main/jniLibs/arm64-v8a
"$NDK/bin/clang++" --target=aarch64-unknown-linux-android24 --sysroot="$SYS" -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" -Iapp/src/main/cpp/pkg_engine -std=c++17 -O2 -fPIC -shared -Wall -Wextra -Werror -fexceptions -frtti app/src/main/cpp/pkg_engine/pkg_engine_core.cpp app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp app/src/main/cpp/pkg_engine/pkg_engine_crypto.cpp app/src/main/cpp/pkg_engine/pfs_external_structs.cpp app/src/main/cpp/pkg_engine/pfs_external_tree.cpp app/src/main/cpp/pkg_engine/pfs_external_layout.cpp app/src/main/cpp/pkg_engine/pfs_external_image.cpp app/src/main/cpp/pkg_engine/pfs_external_validate.cpp app/src/main/cpp/pkg_engine/pfs_external_file.cpp app/src/main/cpp/pkg_engine/pfs_external_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_source_stream.cpp app/src/main/cpp/pkg_engine/pfs_external_crypto_plan.cpp app/src/main/cpp/pkg_engine/pfs_external_hmac.cpp app/src/main/cpp/pkg_engine/pfs_external_xts.cpp app/src/main/cpp/pkg_engine/pfs_external_pipeline.cpp -lc++_shared -o app/src/main/jniLibs/arm64-v8a/libthemepkg.so
```

## Compilar APK

En Android, el wrapper puede no tener permiso ejecutable. Usa:

```bash
bash gradlew assembleDebug
```

O, si prefieres habilitarlo una vez:

```bash
chmod +x gradlew
./gradlew assembleDebug
```

No vuelvas a compilar `libthemeaudio.so`: este parche no lo toca. Comprueba que la APK incluya las dos bibliotecas:

```bash
unzip -l app/build/outputs/apk/debug/app-debug.apk | grep -E 'lib/arm64-v8a/(libthemepkg|libthemeaudio|libc\+\+_shared)\.so'
```

## Prueba funcional

1. Abre un proyecto con fondo de inicio configurado.
2. Pulsa **Generar / actualizar GP4**.
3. Comprueba que existan `sce_sys/pic1.png` y `sce_sys/icon0.png`.
4. Abre el `.gp4` como texto y confirma que contenga `targ_path="sce_sys/pic1.png"` y `targ_path="sce_sys/icon0.png"`.

Este parche corrige el manifiesto GP4 y genera los recursos metadata de respaldo. No convierte por sí solo el proyecto en un PKG instalable ni acredita firma retail de Sony.
