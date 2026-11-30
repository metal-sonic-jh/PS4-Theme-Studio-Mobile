# PS4 Theme Studio Mobile — GP4 Background Path Fix

Este parche modifica únicamente `app/src/main/cpp/pkg_engine/pkg_engine_core.cpp`.

## Corrección

El generador conserva los nombres de archivo originales como `orig_path`, pero ahora escribe estos destinos exactos en el GP4:

- `texture/background/background_home.png` → `texture/background/homescreen.png`
- `texture/background/background_functions.png` → `texture/background/functionscreen.png`

También acepta proyectos que ya tengan directamente `homescreen.png` y `functionscreen.png`.

## Validaciones añadidas

- No permite generar el GP4 si falta el fondo de inicio.
- No permite generar el GP4 si falta el fondo de funciones.
- Detecta colisiones si dos archivos terminan asignados a la misma ruta de destino.
- Construye `rootdir` usando las rutas destino, no las rutas de origen.

El resto del generador PARAM.SFO/GP4 permanece igual. No se modifica JNI, Kotlin, Gradle, CMake ni ningún archivo del convertidor de audio.

## Aplicación

1. Haz una copia de seguridad del proyecto.
2. Descomprime el ZIP y fusiona `app/` con la carpeta `app/` del proyecto.
3. Reemplaza únicamente `pkg_engine_core.cpp`.
4. Desde la raíz del proyecto, compila la biblioteca nativa:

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
```

5. Compila la APK:

```bash
./gradlew assembleDebug
```

## Prueba de desarrollo

El núcleo C++ se compiló con `g++ -std=c++17 -Wall -Wextra -Werror`. Se generaron un SFO y un GP4 de prueba, y se verificaron estas dos líneas:

```xml
<file targ_path="texture/background/functionscreen.png" orig_path="theme\\texture\\background\\background_functions.png"/>
<file targ_path="texture/background/homescreen.png" orig_path="theme\\texture\\background\\background_home.png"/>
```

La prueba confirma la generación XML y el mapeo de rutas. La validación final en consola PS4 corresponde a la prueba de instalación/aplicación del PKG.
