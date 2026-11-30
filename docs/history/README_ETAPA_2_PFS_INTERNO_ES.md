# PS4 Theme Studio Mobile — Etapa 2: constructor PFS interno

## Objetivo

Esta etapa añade al motor C++ nativo la creación de la imagen PFS interna que contiene los recursos del tema estático. Es un paso intermedio de la generación del PKG, no un PKG instalable.

## Cambios incluidos

- Constructor PFS interno en C++17 para bloques de 64 KiB.
- Estructuras PFS: superroot, inodos D32, directorios `uroot`, entradas de directorio y `flat_path_table`.
- Preservación de directorios vacíos del proyecto.
- Exclusión de los archivos y directorios internos del editor (`GP4/`, `imports/`, `.app-settings/`, `project.json`, temporales).
- Exclusión de `sce_sys/param.sfo` y de los archivos reconocidos como entradas especiales del PKG, que pertenecen al contenedor PKG y no al PFS interno.
- Alias de nombres de fondos compatibles con PS4:
  - `texture/background/background_home.png` → `texture/background/homescreen.png`
  - `texture/background/background_functions.png` → `texture/background/functionscreen.png`
- Validación de `theme.xml`, `sce_sys/param.sfo`, `texture/`, `sound/` y los dos fondos requeridos.
- Integración JNI y método Java `NativePkgEngine.buildInnerPfs(...)`.
- Acción nueva en la pantalla del proyecto: **Construir PFS interno (prueba)**.
- ABI del motor actualizado de 2 a 3.

## Archivo de salida

La aplicación guarda la imagen dentro del proyecto:

`GP4/<Nombre_del_tema>_inner.pfs`

El directorio `GP4/` está excluido del contenido PFS, así que la imagen no se incluye a sí misma.

## Pruebas efectuadas

La imagen nativa se abrió con el extractor `pfs_extract` de LibOrbisPkg. Se comparó el árbol extraído con el PFS de referencia generado por LibOrbisPkg:

- 15 archivos extraídos en cada árbol.
- Rutas relativas idénticas.
- SHA-256 idéntico para todos los archivos.
- Cabecera PFS: versión 1, magic 20130315, bloques de 65536 bytes.
- 24 inodos, 95 bloques de datos y 1 bloque de inodos, igual que la referencia.
- Tamaño nativo: 6,225,920 bytes (95 bloques completos). El extractor abrió la imagen sin errores.
- Compilación host C++ con `-Wall -Wextra -Werror`: correcta.
- Compilación host del JNI: correcta.
- Prueba adicional guardando el resultado dentro de `GP4/`: correcta.

La compilación ARM64/Android y la prueba en el teléfono todavía deben ejecutarse en COTG con el NDK instalado allí.

## Archivos modificados

- `app/src/main/cpp/pkg_engine/pkg_engine_core.cpp`
- `app/src/main/cpp/pkg_engine/pkg_engine_core.h`
- `app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp`
- `app/src/main/java/com/ps4theme/studio/NativePkgEngine.java`
- `app/src/main/java/com/ps4theme/studio/NativePkgTest.java`
- `app/src/main/java/com/ps4theme/studio/MainActivity.kt`

No se modificó ningún archivo del convertidor ATRAC9/AT9 ni sus bibliotecas.

## Instalación del parche en COTG

1. Haz una copia de seguridad del proyecto.
2. Descomprime el parche y fusiona su carpeta `app/` con la carpeta `app/` del proyecto. Acepta reemplazar los seis archivos listados arriba.
3. Abre la terminal en la raíz del proyecto y ejecuta:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export ANDROID_NDK_HOME="$NDK"
export NDK_HOME="$NDK"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"

mkdir -p app/src/main/jniLibs/arm64-v8a
"$NDK/bin/clang++" \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -std=c++17 -O2 -fPIC -shared \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_engine_core.cpp \
  app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp \
  -lc++_shared \
  -o app/src/main/jniLibs/arm64-v8a/libthemepkg.so

./gradlew assembleDebug
```

4. Instala el APK nuevo.
5. Abre un proyecto de tema y pulsa **Construir PFS interno (prueba)**.
6. Revisa el resultado en `Download/Themes Files/<Nombre del tema>/GP4/`.

## Qué queda para la etapa siguiente

El PFS interno todavía no se puede instalar en PS4 por sí solo. La siguiente fase debe crear el PFS externo firmado/cifrado y luego el contenedor PKG con sus entradas, hashes, claves y metadatos. Esta etapa no intenta generar firmas retail de Sony.
