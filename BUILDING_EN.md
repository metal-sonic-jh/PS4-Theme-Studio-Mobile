# Building PS4 Theme Studio Mobile 1.02

## Scope

Android application for creating static PS4 themes and generating the PKG on the device. Dynamic themes are outside the current scope. The app packages ARM64 JNI libraries: `libthemepkg.so`, `libthemevag.so` and `libthemeaudio.so`. The KVAG (music), VAGp (navigation) and ATRAC9 engines are separate components; do not interchange their profiles.

## Required tools

- AndroidIDE on Android, or Android Studio on a compatible Linux computer.
- JDK 17 or newer (the project was built with Java 21).
- Included Gradle Wrapper (`./gradlew`); a globally installed Gradle is not required.
- Android SDK with the platform specified by `compileSdk` in `app/build.gradle.kts`, Android Build Tools and Platform Tools.
- A complete Android NDK, including Clang/LLVM, sysroot and libc++ for the host running Gradle. The version used for AndroidIDE validation was NDK `29.0.14206865`; another compatible version may be used if its path is configured accordingly.
- Bash. CMake is only required for auxiliary tasks that explicitly need it; a global Gradle installation is not required.
- Target Android ABI: `arm64-v8a`.

## Building with AndroidIDE / Termux

1. Extract the complete ZIP into a working directory. The project root must contain `settings.gradle.kts`, `build.gradle.kts`, `gradlew` and `app/`.
2. Open a terminal in that root directory. You do not need to change wrapper permissions because it is invoked through `bash gradlew`.

3. Configure the actual SDK and NDK locations. **These paths are examples, not fixed locations**. In the AndroidIDE environment used to validate this version, the SDK was at `$HOME/android-sdk` and the NDK at `$ANDROID_HOME/ndk/29.0.14206865`. If your installation is in another directory or uses another version, adjust `ANDROID_HOME` and `NDK`:

   ```bash
   export ANDROID_HOME="${ANDROID_HOME:-$HOME/android-sdk}"
   export ANDROID_SDK_ROOT="$ANDROID_HOME"
   export NDK="${NDK:-$ANDROID_HOME/ndk/29.0.14206865}"
   export ANDROID_NDK_HOME="$NDK"
   ```

4. Locate Clang and the sysroot **inside that NDK**. Do not assume they are directly under `NDK/bin` or that the host directory always has the same name. Depending on the platform, the NDK may use names such as `linux-arm64`, `linux-aarch64` or `linux-x86_64`:

   ```bash
   if [ -z "${CXX:-}" ]; then
     CXX="$(find "$NDK/toolchains/llvm/prebuilt" -name clang++ -print -quit)"
   fi
   export CXX
   export SYS="${SYS:-$(cd "$(dirname "$CXX")/../sysroot" && pwd)}"
   ```

   Check that the paths exist before building:

   ```bash
   test -x "$CXX" && test -d "$SYS" && test -f "$SYS/usr/include/c++/v1/cstddef" && echo "NDK ready: $CXX"
   ```

   If `find` does not return a compiler, check that the NDK installation is complete and that `NDK` points to the root directory of the installed version. If the sysroot is not next to the compiler, set `SYS` manually to its actual location. You can also set `CXX` manually if you know the exact location of `clang++`.

5. Build from the project root, in **the same terminal session** where you exported the variables. In AndroidIDE, projects are often stored under `/storage/emulated/0/Download`, a shared-storage location where Gradle may fail while writing its cache (`I/O error` in `.gradle/.../executionHistory.bin`). To avoid this, keep both the global and project caches in the app's private storage:

   ```bash
   export GRADLE_USER_HOME="$HOME/.gradle"
   bash gradlew --stop
   bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug
   ```

   This does not change app source code or theme files; it only moves Gradle cache data out of `Download`. If your environment does not show I/O errors, the regular `bash gradlew --no-daemon assembleDebug` command is also fine.

6. The debug APK is generated at:

   `app/build/outputs/apk/debug/app-debug.apk`

### AndroidIDE validation example

On the device used to validate this version, the NDK was ARM64 and its actual paths were:

- Clang: `$NDK/toolchains/llvm/prebuilt/linux-arm64/bin/clang++`
- Sysroot: `$NDK/toolchains/llvm/prebuilt/linux-arm64/sysroot`

For this reason, `CXX` and `SYS` had to be exported. The `linux-arm64` path applies to that environment; another device may use a different name. The detection procedure in step 4 avoids hardcoding that name in the instructions.

The `buildThemeAudioNative`, `buildThemePkgNativeQ27` and `buildThemeVagNative` tasks run automatically before `preBuild` and rebuild all three JNI libraries from source. The audio task runs `tests/build_themeaudio_atrac9_android.sh` through CMake; the other two run their ARM64 build scripts. All three read the `NDK`, `CXX` and `SYS` variables. Therefore, `assembleDebug` rebuilds `libthemeaudio.so`, `libthemepkg.so` and `libthemevag.so` before packaging the APK; you do not need to build these libraries manually.

## Building with Android Studio / Linux

Set `ANDROID_HOME` and `ANDROID_SDK_ROOT` to the actual SDK location and install the Android platform and Build Tools required by `compileSdk`. Set `NDK` to the root directory of a complete NDK installation. Locate `clang++` under `NDK/toolchains/llvm/prebuilt/<host>/bin/` and set `CXX`; set `SYS` to the matching sysroot, usually `NDK/toolchains/llvm/prebuilt/<host>/sysroot`. The `<host>` value depends on the system running Gradle, for example `linux-x86_64`, `linux-aarch64` or `linux-arm64`. Then run `bash gradlew --no-daemon assembleDebug`.

## Troubleshooting

- `ERROR: define NDK=...`: Gradle did not receive a valid path. Set `NDK` to the root directory of the installed version, not to `bin/` or `sysroot/`.
- `clang++ or sysroot not found`: check `CXX` and `SYS`. The PKG build script needs both to be set correctly; it does not assume that `clang++` is located in `NDK/bin`.
- `cstddef not found`: check that `SYS/usr/include/c++/v1/cstddef` exists. Install a complete NDK with libc++; do not copy loose headers from another installation.
- Linker error involving `libc++_shared.so`: check that `app/src/main/jniLibs/arm64-v8a/libc++_shared.so` matches the runtime used by the native engines.
- `I/O error` in `.gradle/.../executionHistory.bin`, `Could not add entry` or `Could not stop all services`: this usually means Gradle could not write or close its cache on shared storage. Stop Gradle and retry with `export GRADLE_USER_HOME="$HOME/.gradle"` and `bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug`. This error alone does not indicate a source-code build failure.
- To see the first useful error, run the same build command with `--stacktrace`. Do not manually delete or replace `.so` files without rebuilding and checking their ABI.
- If you switch terminals, export `ANDROID_HOME`, `ANDROID_SDK_ROOT`, `NDK`, `ANDROID_NDK_HOME`, `CXX` and `SYS` again; exported variables only remain in the current session.

## Files that must not be deleted

Do not delete `app/src/main/cpp/`, `app/src/main/jniLibs/`, `audio-engine/`, `tests/`, `gradle/`, `gradlew`, Gradle files, `assets/` resources or the reference data used by PKG-engine validation. Test source files and validation scripts are intentionally retained in the repository.

---

**Spanish build instructions:** [BUILDING_ES.md](BUILDING_ES.md) · [Spanish project overview](README.md)
