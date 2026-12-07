plugins {
    id("com.android.application")
}

android {
    namespace = "com.ps4theme.studio"
    compileSdk = 36

    defaultConfig {
        applicationId = "com.ps4theme.studio"
        minSdk = 30
        targetSdk = 34
        versionCode = 18
        versionName = "1.02"
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}


// Rebuild the native audio library, including the offline LibAtrac9 decoder, before APK packaging.
val buildThemeAudioNative = tasks.register<Exec>("buildThemeAudioNative") {
    val script = rootProject.file("tests/build_themeaudio_atrac9_android.sh")
    val nativeSources = rootProject.fileTree("app/src/main/cpp") {
        include("**/*.c", "**/*.cpp", "**/*.h", "CMakeLists.txt")
    }
    inputs.file(script)
    inputs.files(nativeSources)
    outputs.file(rootProject.file("app/src/main/jniLibs/arm64-v8a/libthemeaudio.so"))
    outputs.upToDateWhen { false }
    workingDir(rootProject.projectDir)
    commandLine("bash", script.absolutePath)
}

// Rebuild the package-engine JNI library from the patched sources before APK packaging.
val buildThemePkgNativeQ27 = tasks.register<Exec>("buildThemePkgNativeQ27") {
    val script = rootProject.file("tests/build_themepkg_q27_android.sh")
    val nativeSources = rootProject.fileTree("app/src/main/cpp/pkg_engine") {
        include("**/*.cpp", "**/*.h")
    }
    inputs.file(script)
    inputs.files(nativeSources)
    outputs.file(rootProject.file("app/src/main/jniLibs/arm64-v8a/libthemepkg.so"))
    workingDir(rootProject.projectDir)
    commandLine("bash", script.absolutePath)
}

// Build the two independent VAG profiles (KVAG music + VAGp navigation) from
// the current sources. Always rebuild: the ZIP may contain an older
// libthemevag.so that exports KVAG JNI but not the newer VAGp JNI entry point.
val buildThemeVagNative = tasks.register<Exec>("buildThemeVagNative") {
    val script = rootProject.file("tests/build_themevag_android.sh")
    val nativeSources = rootProject.fileTree("app/src/main/cpp/vag") {
        include("**/*.cpp", "**/*.h")
    }
    inputs.file(script)
    inputs.files(nativeSources)
    outputs.file(rootProject.file("app/src/main/jniLibs/arm64-v8a/libthemevag.so"))
    outputs.upToDateWhen { false }
    workingDir(rootProject.projectDir)
    commandLine("bash", script.absolutePath)
}

tasks.matching { it.name == "preBuild" }.configureEach {
    dependsOn(buildThemeAudioNative, buildThemePkgNativeQ27, buildThemeVagNative)
}
