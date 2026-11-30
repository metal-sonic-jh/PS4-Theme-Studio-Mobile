# PS4 Theme Studio Mobile — Etapa 1: motor nativo ARM64

## Archivos añadidos

- `NativePkgEngine.java`: interfaz Java/JNI del motor independiente.
- `pkg_engine/pkg_engine_core.h/.cpp`: núcleo C++17 para validar un tema estático y generar su manifiesto GP4.
- `pkg_engine/pkg_engine_jni.cpp`: puente JNI.
- `NativePkgTest.java`: conserva la prueba anterior y ahora verifica también que `libthemepkg.so` cargue y responda con la versión 1.

## Qué hace esta primera entrega

Genera un GP4 XML para un tema PS4 con:

- `volume_type=pkg_ps4_theme`.
- Sin `chunk_info` ni atributos de almacenamiento propios de paquetes de aplicaciones.
- Entradas `targ_path` y `orig_path` para todos los archivos del tema.
- Árbol de directorios `rootdir`.
- Omite la carpeta `GP4/` para no incluir el manifiesto dentro de sí mismo.
- Guarda el GP4 en `Download/Themes Files/<Tema>/GP4/<Tema>.gp4` cuando se invoque con esa ruta.

Valida la estructura raíz esperada: `theme.xml`, `sound/`, `texture/` y `sce_sys/param.sfo`.

## Importante: alcance

Esta es la primera pieza real del motor nativo: **validación del tema + generación GP4**. Todavía NO construye el PKG final. Para eso faltan PFS interno/externo, SFO binario, cifrado, tablas de entradas, claves derivadas y hashes/finalización PKG. No se afirma compatibilidad de instalación hasta completar y probar esas fases. El objetivo sigue siendo fake/debug PKG para GoldHEN, no firma retail de Sony.

## Integración

Extrae el ZIP y copia su carpeta `app/` sobre el proyecto existente, fusionando carpetas. Acepta reemplazar `NativePkgTest.java`; NO reemplaces `MainActivity.kt`, `app/src/main/cpp/CMakeLists.txt` ni archivos del motor de audio. No modifica `audio-engine/`, `themeaudio_jni.cpp`, `libthemeaudio.so` ni el encoder ATRAC9.

## Compilar la biblioteca C++ ARM64

Desde la raíz del proyecto en COTG:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
mkdir -p app/src/main/jniLibs/arm64-v8a
"$NDK/bin/clang++" \
  --target=aarch64-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" -L"$SYS/usr/lib/" \
  -std=c++17 -O2 -fPIC -shared -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_engine_core.cpp \
  app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp \
  -lc++_shared \
  -o app/src/main/jniLibs/arm64-v8a/libthemepkg.so
```

No borres `libthemepkg_test.so` todavía. La app necesita ambas bibliotecas durante esta comprobación. Después ejecuta `assembleDebug`, instala la APK y abre la app. El mensaje esperado sigue siendo `Prueba JNI correcta: 2026`; ahora significa que la biblioteca de prueba y el nuevo motor C++ cargaron, y que el motor reportó versión 1.

## API que usará la siguiente integración de interfaz

```java
NativePkgEngine.isAvailable();
NativePkgEngine.version(); // 1

NativePkgEngine.generateGp4(
    themeRootPath,
    themeRootPath + "/GP4/NombreTema.gp4",
    contentId
);
```

El Content ID debe seguir el patrón `XXXXXX-CUSA00000_00-ABCDEFGHIJKLMNOP`.
