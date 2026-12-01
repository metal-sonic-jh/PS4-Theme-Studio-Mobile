from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt"
JAVA = ROOT / "app/src/main/java/com/ps4theme/studio/NativeAudioEngine.java"
BUILD = ROOT / "app/build.gradle.kts"
MANIFEST = ROOT / "app/src/main/AndroidManifest.xml"
CMAKE_APP = ROOT / "app/src/main/cpp/CMakeLists.txt"
JNI = ROOT / "app/src/main/cpp/src/themeaudio_jni.cpp"
README = ROOT / "README_ES.md"
BUILD_GUIDE = ROOT / "audio-engine/BUILD_COTG_ES.md"
CHANGELOG = ROOT / "CHANGELOG_0.3.2_AUDIO_CONVERTER_ES.md"

main = MAIN.read_text(encoding="utf-8")
java = JAVA.read_text(encoding="utf-8")
build = BUILD.read_text(encoding="utf-8")
manifest = MANIFEST.read_text(encoding="utf-8")
cmake = CMAKE_APP.read_text(encoding="utf-8")
jni = JNI.read_text(encoding="utf-8")
readme = README.read_text(encoding="utf-8")
guide = BUILD_GUIDE.read_text(encoding="utf-8")
changelog = CHANGELOG.read_text(encoding="utf-8")

checks = {
    "version_code_11": "versionCode = 11" in build,
    "version_name_0_3_2": 'versionName = "0.3.2-audio-converter-alpha"' in build,
    "runtime_version_0_3_2": 'APP_VERSION = "0.3.2-audio-converter-alpha"' in main,
    "prepared_at9_import_retained": '"bgm_home.at9", "at9", true' in main and "launchSoundPicker(target)" in main,
    "kvag_picker_request": "PICK_AUDIO_KVAG = 4108" in main and "startActivityForResult(intent, PICK_AUDIO_KVAG)" in main,
    "native_converter_available_gate": "NativeAudioEngine.isAvailable()" in main,
    "conversion_options_capped_at_144_kbps": "val bitrates = listOf(72, 96, 120, 144)" in main and "Repetir la música automáticamente" in main and "val bitrates = listOf(72, 96, 120, 144, 168, 192)" not in main,
    "conversion_calls_jni": "NativeAudioEngine.convertKvagFile(" in main,
    "kvag_header_checked_before_jni": main.index("validateKvagInput(inputTemp)") < main.index("NativeAudioEngine.convertKvagFile("),
    "vagp_excluded_from_converter": "VAGp/PS-ADPCM" in main and '!= "KVAG"' in main,
    "output_at9_validated": "validateAt9File(encodedTemp)" in main,
    "converted_output_fixed_name": 'File(soundDir, "bgm_home.at9")' in main,
    "theme_music_enabled_after_conversion": "setHomeMusicEnabled(project, true)" in main,
    "three_vag_effects_still_imported": all(x in main for x in ['"se_cursor.vag", "vag"', '"se_decide.vag", "vag"', '"se_cancel.vag", "vag"']),
    "at9_signature_validation": all(x in main for x in ['"RIFF"', '"WAVE"', '"fmt "', '"data"', "0xfffe"]),
    "vag_effect_signature_validation": all(x in main for x in ['"KVAG"', '"VAGp"']),
    "jni_loader_library_name": 'System.loadLibrary("themeaudio")' in java,
    "jni_export_matches_java": "Java_com_ps4theme_studio_NativeAudioEngine_nativeConvertKvagFile" in jni and "nativeConvertKvagFile" in java,
    "cmake_shared_library_target": "add_library(themeaudio SHARED" in cmake,
    "cmake_has_all_native_sources": all(x in cmake for x in ["src/themeaudio_jni.cpp", "src/kvag_decoder.cpp", "at9/at9_encoder.cpp", "at9/at9_snd0.cpp", "at9/at9_tables.cpp"]),
    "cmake_cxx17": "cxx_std_17" in cmake,
    "cotg_path_in_build_guide": "app/src/main/cpp/CMakeLists.txt" in guide and "app/src/main/jniLibs/arm64-v8a/libthemeaudio.so" in guide,
    "readme_explains_both_music_paths": all(x in readme for x in ["Importar AT9", "VAG → AT9", "bgm_home.at9"]),
    "offline_no_internet_permission": "android.permission.INTERNET" not in manifest,
    "xmb_preview_preserved": 'private var previewMode: String = "functions"' in main and "visibleFunctionItems().forEach" in main,
    "license_and_notices_present": (ROOT / "audio-engine/LICENSE-GPL-3.0.txt").is_file() and (ROOT / "audio-engine/NOTICES-upstream.md").is_file(),
    "changelog_mentions_native_converter": "Conversor ATRAC9 restaurado" in changelog,
}

failed = [key for key, value in checks.items() if not value]
for key, value in checks.items():
    print(f"{'PASS' if value else 'FAIL'}  {key}")
print(f"\n{len(checks)-len(failed)}/{len(checks)} checks passed")
if failed:
    sys.exit(1)
