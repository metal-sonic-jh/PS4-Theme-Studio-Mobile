#!/usr/bin/env python3
"""Static regression checks for the PS4 Theme Studio Mobile 1.00 source tree."""
from pathlib import Path
import json
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
MAIN_PATH = ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt"
BUILD_PATH = ROOT / "app/build.gradle.kts"
STRINGS_PATH = ROOT / "app/src/main/assets/localization/strings.json"
GRADLE_PROPERTIES = ROOT / "gradle.properties"
GITIGNORE = ROOT / ".gitignore"
MAIN = MAIN_PATH.read_text(encoding="utf-8")
BUILD = BUILD_PATH.read_text(encoding="utf-8")
STRINGS = json.loads(STRINGS_PATH.read_text(encoding="utf-8"))

# Get supported language identifiers from the same Kotlin declaration used by the app.
lang_block = MAIN.split("private fun supportedLanguages()", 1)[1].split("private fun showLanguagePicker", 1)[0]
app_languages = set(re.findall(r'"([a-z]{2})"\s+to\s+"', lang_block))
json_languages = set(STRINGS["languages"])
reference_keys = set(STRINGS["languages"].get("en", {}))

checks = {
    "version_name_1_00": 'versionName = "1.00"' in BUILD,
    "version_code_16": "versionCode = 16" in BUILD,
    "compile_sdk_36_for_androidide_sdk": "compileSdk = 36" in BUILD,
    "gradle_wrapper_9_6_1": "gradle-9.6.1-bin.zip" in (ROOT / "gradle/wrapper/gradle-wrapper.properties").read_text(encoding="utf-8"),
    "agp_9_3_1": 'id("com.android.application") version "9.3.1" apply false' in (ROOT / "build.gradle.kts").read_text(encoding="utf-8"),
    "pkg_native_script_detects_standard_ndk": '"$NDK/toolchains/llvm/prebuilt/linux-aarch64/bin/clang++"' in (ROOT / "tests/build_themepkg_q27_android.sh").read_text(encoding="utf-8"),
    "pkg_native_script_keeps_androidide_ndk_layout": '"$NDK/bin/clang++"' in (ROOT / "tests/build_themepkg_q27_android.sh").read_text(encoding="utf-8"),
    "theme_reload_in_empty_home": 'actionButton("↻  Recargar temas", false) { showHome() }' in MAIN,
    "theme_reload_in_populated_home": MAIN.count('actionButton("↻  Recargar temas", false) { showHome() }') == 2,
    "music_kvag_library_reload": 'actionButton("↻  Recargar archivos", false) { showMusicAudioConverter() }' in MAIN,
    "navigation_vagp_library_reload": 'actionButton("↻  Recargar archivos", false) { showNavigationAudioConverter() }' in MAIN,
    "theme_scan_revalidates_projects": "root.listFiles()?.filter { it.isDirectory && isValidProject(it) }" in MAIN,
    "music_scan_validates_kvag_profile": "runCatching { validateKvagInput(it) }.isSuccess" in MAIN,
    "navigation_scan_validates_vagp_profile": "runCatching { validateVagpInput(it) }.isSuccess" in MAIN,
    "kvag_vagp_profiles_stay_separate": 'AudioBrowserMode.KVAG_IMPORT -> vagMusicThemeDir()' in MAIN and 'AudioBrowserMode.VAGP_IMPORT -> vagNavigationDir()' in MAIN,
    "no_machine_specific_aapt2_override": "android.aapt2FromMavenOverride=" not in GRADLE_PROPERTIES.read_text(encoding="utf-8"),
    "local_nomedia_is_ignored": ".nomedia" in GITIGNORE.read_text(encoding="utf-8") and not (ROOT / ".nomedia").exists(),
    "main_activity_comment_matches_release": "PS4 Theme Studio Mobile 1.00 static theme editor." in MAIN,
    "all_supported_languages_have_catalogs": (app_languages - {"es"}) == json_languages,
    "all_locales_have_identical_keys": all(set(values) == reference_keys for values in STRINGS["languages"].values()),
    "no_empty_translations": all(str(value).strip() for values in STRINGS["languages"].values() for value in values.values()),
    "theme_refresh_translation_present": all("↻  Recargar temas" in values for values in STRINGS["languages"].values()),
    "audio_refresh_translation_present": all("↻  Recargar archivos" in values for values in STRINGS["languages"].values()),
    "fixed_conversion_messages_translated": all(
        phrase in STRINGS["languages"][lang]
        for lang in json_languages
        for phrase in (
            "Decodificando MP3 a PCM16 y codificando KVAG/IMA SSI a 44.1 kHz estéreo. No cierres la aplicación.",
            "Decodificando KVAG y codificando ATRAC9. No cierres la aplicación.",
        )
    ),
    "dynamic_ui_fragments_translated": all(
        phrase in STRINGS["fragments"][lang]
        for lang in json_languages
        for phrase in ("Convertir seleccionados", "Vista previa de ", "Icono de ", "Opciones de ", "bytes")
    ),
    "fragment_catalogs_have_identical_keys": all(
        set(values) == set(STRINGS["fragments"]["en"])
        for values in STRINGS["fragments"].values()
    ),
}

failed = [name for name, passed in checks.items() if not passed]
for name, passed in checks.items():
    print(f"{'PASS' if passed else 'FAIL'}  {name}")
print(f"\n{len(checks) - len(failed)}/{len(checks)} checks passed")
if failed:
    sys.exit(1)
