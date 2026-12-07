# Compilar PS4 Theme Studio Mobile 1.02

## Alcance

Aplicación Android para crear temas estáticos de PS4 y generar el PKG desde el dispositivo. Los temas dinámicos no forman parte del alcance actual. La app empaqueta bibliotecas JNI ARM64: `libthemepkg.so`, `libthemevag.so` y `libthemeaudio.so`. Los motores KVAG (música), VAGp (navegación) y ATRAC9 son componentes distintos; no intercambiar sus perfiles.

## Herramientas necesarias

- AndroidIDE en Android, o Android Studio en un equipo Linux compatible.
- JDK 17 o superior (el proyecto se ha compilado con Java 21).
- Gradle Wrapper incluido (`./gradlew`); no hace falta instalar Gradle global.
- Android SDK con la plataforma indicada por `compileSdk` en `app/build.gradle.kts`, Android Build Tools y Platform Tools.
- Android NDK completo, con Clang/LLVM, sysroot y libc++ para el host donde se ejecuta Gradle. La versión usada en la validación AndroidIDE fue NDK `29.0.14206865`; se puede usar otra versión compatible si se ajusta su ruta.
- Bash. CMake solo es necesario para tareas auxiliares que lo indiquen; no se necesita instalar un Gradle global.
- ABI Android de salida: `arm64-v8a`.

## Compilación en AndroidIDE / Termux

1. Extrae el ZIP completo en una carpeta de trabajo. La raíz del proyecto debe contener `settings.gradle.kts`, `build.gradle.kts`, `gradlew` y `app/`.
2. Abre una terminal en esa raíz. En AndroidIDE puedes invocar el wrapper con `bash gradlew`, sin cambiar permisos:

   ```bash
   bash gradlew --version
   ```

3. Configura la ubicación real del SDK y del NDK. **Estas rutas son ejemplos, no rutas fijas**. En AndroidIDE usado para validar esta versión, el SDK estaba en `$HOME/android-sdk` y el NDK en `$ANDROID_HOME/ndk/29.0.14206865`. Si tu instalación está en otra carpeta o usa otra versión, cambia `ANDROID_HOME` y `NDK`:

   ```bash
   export ANDROID_HOME="${ANDROID_HOME:-$HOME/android-sdk}"
   export ANDROID_SDK_ROOT="$ANDROID_HOME"
   export NDK="${NDK:-$ANDROID_HOME/ndk/29.0.14206865}"
   export ANDROID_NDK_HOME="$NDK"
   ```

4. Localiza Clang y el sysroot **dentro de ese NDK**. No supongas que están directamente en `NDK/bin` ni que la carpeta del host se llama siempre igual. Según la plataforma, el NDK puede usar nombres como `linux-arm64`, `linux-aarch64` o `linux-x86_64`:

   ```bash
   if [ -z "${CXX:-}" ]; then
     CXX="$(find "$NDK/toolchains/llvm/prebuilt" -name clang++ -print -quit)"
   fi
   export CXX
   export SYS="${SYS:-$(cd "$(dirname "$CXX")/../sysroot" && pwd)}"
   ```

   Comprueba que las rutas existan antes de compilar:

   ```bash
   test -x "$CXX" && test -d "$SYS" && test -f "$SYS/usr/include/c++/v1/cstddef" && echo "NDK listo: $CXX"
   ```

   Si `find` no devuelve un compilador, revisa que el NDK esté completo y que `NDK` apunte a la carpeta raíz de la versión instalada. Si el sysroot no está junto al compilador, define `SYS` manualmente con la ruta real. También puedes definir `CXX` manualmente si conoces la ubicación exacta de `clang++`.

5. Compila desde la raíz del proyecto, en **la misma terminal** donde exportaste las variables. En AndroidIDE, el proyecto suele estar dentro de `/storage/emulated/0/Download`, un almacenamiento compartido donde Gradle puede fallar al escribir su caché (`I/O error` en `.gradle/.../executionHistory.bin`). Para evitarlo, coloca tanto la caché global como la caché del proyecto en el almacenamiento privado de la aplicación:

   ```bash
   export GRADLE_USER_HOME="$HOME/.gradle"
   bash gradlew --stop
   bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug
   ```

   Este ajuste no cambia el código de la app ni los archivos del tema; solo mueve los datos de caché de Gradle fuera de `Download`. Si tu entorno no presenta errores de E/S, puedes usar el comando normal `bash gradlew --no-daemon assembleDebug`.

6. El APK debug se genera en:

   `app/build/outputs/apk/debug/app-debug.apk`

### Ejemplo validado en AndroidIDE

En el dispositivo usado para validar esta versión, el NDK era ARM64 y sus rutas reales eran:

- Clang: `$NDK/toolchains/llvm/prebuilt/linux-arm64/bin/clang++`
- Sysroot: `$NDK/toolchains/llvm/prebuilt/linux-arm64/sysroot`

Por eso fue necesario exportar `CXX` y `SYS`. La ruta `linux-arm64` corresponde a ese entorno; en otro dispositivo puede cambiar. El procedimiento de detección del paso 4 evita fijar ese nombre en las instrucciones.

Las tareas `buildThemeAudioNative`, `buildThemePkgNativeQ27` y `buildThemeVagNative` se ejecutan automáticamente antes de `preBuild` y reconstruyen las tres bibliotecas JNI a partir del código fuente. La tarea de audio ejecuta `tests/build_themeaudio_atrac9_android.sh` con CMake; las otras dos ejecutan sus scripts de compilación ARM64. Todas leen las variables `NDK`, `CXX` y `SYS`. Por tanto, `assembleDebug` reconstruye `libthemeaudio.so`, `libthemepkg.so` y `libthemevag.so` antes de empaquetar la APK; no es necesario compilar manualmente las bibliotecas por separado.

## Compilación desde Android Studio / Linux

Configura `ANDROID_HOME` y `ANDROID_SDK_ROOT` con la ubicación real del SDK e instala la plataforma Android y Build Tools requeridas por `compileSdk`. Define `NDK` con la carpeta raíz de un NDK completo. Localiza `clang++` dentro de `NDK/toolchains/llvm/prebuilt/<host>/bin/` y define `CXX`; define `SYS` con el sysroot correspondiente, normalmente `NDK/toolchains/llvm/prebuilt/<host>/sysroot`. El valor `<host>` depende del sistema donde se ejecuta Gradle, por ejemplo `linux-x86_64`, `linux-aarch64` o `linux-arm64`. Después ejecuta `bash gradlew --no-daemon assembleDebug`.

## Solución de problemas

- `ERROR: define NDK=...`: Gradle no recibió una ruta válida. Define `NDK` con la carpeta raíz de la versión instalada, no con `bin/` ni con `sysroot/`.
- `no se encontró clang++ o sysroot`: comprueba `CXX` y `SYS`. El script de PKG necesita que ambos estén definidos correctamente; no presupone que `clang++` esté en `NDK/bin`.
- `cstddef no se encontró`: comprueba que `SYS/usr/include/c++/v1/cstddef` exista. Instala un NDK completo con libc++; no copies encabezados sueltos de otra instalación.
- Error de linker `libc++_shared.so`: comprueba que `app/src/main/jniLibs/arm64-v8a/libc++_shared.so` corresponda al runtime usado por los motores nativos.
- `I/O error` en `.gradle/.../executionHistory.bin`, `Could not add entry` o `Could not stop all services`: normalmente indica que Gradle no pudo escribir o cerrar su caché en el almacenamiento compartido. Detén Gradle y repite usando `export GRADLE_USER_HOME="$HOME/.gradle"` y `bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug`. No es por sí solo evidencia de un fallo del código fuente.
- `libthemeaudio.so no exporta el JNI Java_com_ps4theme_studio_NativeAudioEngine_nativeDecodeAt9File`: el script ahora elimina únicamente su carpeta CMake temporal `.native-build/themeaudio-arm64` y recompila desde cero antes de verificar el símbolo. Esto evita reutilizar objetos o cachés nativos obsoletos. No borra fuentes ni bibliotecas de otras funciones.
- Para ver el primer error útil ejecuta el mismo comando de compilación con `--stacktrace`. No borres ni reemplaces archivos `.so` manualmente sin reconstruir y comprobar su ABI.
- Si cambias de terminal, vuelve a exportar `ANDROID_HOME`, `ANDROID_SDK_ROOT`, `NDK`, `ANDROID_NDK_HOME`, `CXX` y `SYS`; las variables exportadas solo permanecen en la sesión actual.

## Qué no se debe borrar

No elimines `app/src/main/cpp/`, `app/src/main/jniLibs/`, `audio-engine/`, `tests/`, `gradle/`, `gradlew`, los archivos Gradle, recursos `assets/` ni los datos de referencia usados por las validaciones del motor PKG. Las pruebas fuente y scripts de validación se conservan en el repositorio.
