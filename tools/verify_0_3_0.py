#!/usr/bin/env python3
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
gradle = (root / "app/build.gradle.kts").read_text(encoding="utf-8")
main = (root / "app/src/main/java/com/ps4theme/studio/MainActivity.kt").read_text(encoding="utf-8")
java = (root / "app/src/main/java/com/ps4theme/studio/NativeAudioEngine.java").read_text(encoding="utf-8")
jni = (root / "audio-engine/src/themeaudio_jni.cpp").read_text(encoding="utf-8")
cmake = (root / "audio-engine/CMakeLists.txt").read_text(encoding="utf-8")
checks = {
    "current version identity": "versionCode = 11" in gradle and 'versionName = "0.3.2-audio-converter-alpha"' in gradle,
    "runtime version synchronized": 'APP_VERSION = "0.3.2-audio-converter-alpha"' in main,
    "audio editor section is present": 'AUDIO DEL TEMA' in main,
    "KVAG document picker uses dedicated request code": "PICK_AUDIO_KVAG = 4108" in main and "startActivityForResult(intent, PICK_AUDIO_KVAG)" in main,
    "KVAG extension and source signature checks are communicated": 'endsWith(".vag")' in main and "KVAG" in main,
    "native library availability is handled": "NativeAudioEngine.isAvailable()" in main and "COTG C++ Engine" in main,
    "output file is bgm_home.at9": 'File(soundDir, "bgm_home.at9")' in main,
    "homebgm-enable is switched on/off": "setHomeMusicEnabled(project, true)" in main and "setHomeMusicEnabled(project, false)" in main,
    "AT9 RIFF/WAVE output validation exists": "validateAt9File(encodedTemp)" in main and '!= "RIFF"' in main and '!= "WAVE"' in main,
    "JNI bridge has matching exported symbol": "Java_com_ps4theme_studio_NativeAudioEngine_nativeConvertKvagFile" in jni and "nativeConvertKvagFile" in java,
    "CMake builds native audio library": "add_library(themeaudio SHARED" in cmake and "at9_encoder.cpp" in cmake,
    "offline/no internet permission retained": "android.permission.INTERNET" not in (root / "app/src/main/AndroidManifest.xml").read_text(encoding="utf-8"),
    "previous 0.2.6 UI preview still retained": 'private var previewMode: String = "functions"' in main and "visibleFunctionItems().forEach" in main,
    "license and build notes included": (root / "audio-engine/LICENSE-GPL-3.0.txt").is_file() and (root / "audio-engine/README_ES.md").is_file(),
}
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
print(f"\n{sum(checks.values())}/{len(checks)} checks passed")
sys.exit(0 if all(checks.values()) else 1)
