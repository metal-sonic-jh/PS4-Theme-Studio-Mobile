# Compilar PS4 Theme Studio Mobile 1.00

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
2. Abre una terminal en esa raíz y habilita el wrapper:

   ```bash
   chmod +x gradlew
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

5. Compila desde la raíz del proyecto, en **la misma terminal** donde exportaste las variables:

   ```bash
   ./gradlew --no-daemon assembleDebug
   ```

6. El APK debug se genera en:

   `app/build/outputs/apk/debug/app-debug.apk`

### Ejemplo validado en AndroidIDE

En el dispositivo usado para validar esta versión, el NDK era ARM64 y sus rutas reales eran:

- Clang: `$NDK/toolchains/llvm/prebuilt/linux-arm64/bin/clang++`
- Sysroot: `$NDK/toolchains/llvm/prebuilt/linux-arm64/sysroot`

Por eso fue necesario exportar `CXX` y `SYS`. La ruta `linux-arm64` corresponde a ese entorno; en otro dispositivo puede cambiar. El procedimiento de detección del paso 4 evita fijar ese nombre en las instrucciones.

Las tareas `buildThemePkgNativeQ27` y `buildThemeVagNative` se ejecutan antes de `preBuild` y reconstruyen las bibliotecas nativas a partir del código fuente. Ambas leen las variables `NDK`, `CXX` y `SYS`. La biblioteca ATRAC9/audio se entrega en `app/src/main/jniLibs/arm64-v8a/`; si se modifica su fuente, sigue las instrucciones de `audio-engine/BUILD_COTG_ES.md` y verifica el nombre y ABI del `.so` correspondiente.

## Compilación desde Android Studio / Linux

Configura `ANDROID_HOME` y `ANDROID_SDK_ROOT` con la ubicación real del SDK e instala la plataforma Android y Build Tools requeridas por `compileSdk`. Define `NDK` con la carpeta raíz de un NDK completo. Localiza `clang++` dentro de `NDK/toolchains/llvm/prebuilt/<host>/bin/` y define `CXX`; define `SYS` con el sysroot correspondiente, normalmente `NDK/toolchains/llvm/prebuilt/<host>/sysroot`. El valor `<host>` depende del sistema donde se ejecuta Gradle, por ejemplo `linux-x86_64`, `linux-aarch64` o `linux-arm64`. Después ejecuta `./gradlew --no-daemon assembleDebug`.

## Solución de problemas

- `ERROR: define NDK=...`: Gradle no recibió una ruta válida. Define `NDK` con la carpeta raíz de la versión instalada, no con `bin/` ni con `sysroot/`.
- `no se encontró clang++ o sysroot`: comprueba `CXX` y `SYS`. El script de PKG necesita que ambos estén definidos correctamente; no presupone que `clang++` esté en `NDK/bin`.
- `cstddef no se encontró`: comprueba que `SYS/usr/include/c++/v1/cstddef` exista. Instala un NDK completo con libc++; no copies encabezados sueltos de otra instalación.
- Error de linker `libc++_shared.so`: comprueba que `app/src/main/jniLibs/arm64-v8a/libc++_shared.so` corresponda al runtime usado por los motores nativos.
- Para ver el primer error útil ejecuta `./gradlew --no-daemon assembleDebug --stacktrace`. No borres ni reemplaces archivos `.so` manualmente sin reconstruir y comprobar su ABI.
- Si cambias de terminal, vuelve a exportar `ANDROID_HOME`, `ANDROID_SDK_ROOT`, `NDK`, `ANDROID_NDK_HOME`, `CXX` y `SYS`; las variables exportadas solo permanecen en la sesión actual.

## Qué no se debe borrar

No elimines `app/src/main/cpp/`, `app/src/main/jniLibs/`, `audio-engine/`, `tests/`, `gradle/`, `gradlew`, los archivos Gradle, recursos `assets/` ni los datos de referencia usados por las validaciones del motor PKG. Las pruebas fuente y scripts de validación se conservan en el repositorio.
