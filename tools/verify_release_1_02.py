from pathlib import Path
import json
import re
ROOT = Path(__file__).resolve().parents[1]
gradle = (ROOT / "app/build.gradle.kts").read_text()
main = (ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt").read_text()
gradle_tasks = (ROOT / "app/build.gradle.kts").read_text(encoding="utf-8")
strings = json.loads((ROOT / "app/src/main/assets/localization/strings.json").read_text(encoding="utf-8"))
locale_catalogs = strings.get("languages", {})
locale_key_sets_match = bool(locale_catalogs) and all(
    set(catalog) == set(locale_catalogs.get("en", {})) for catalog in locale_catalogs.values()
)
checks = {
    "versionName 1.02": 'versionName = "1.02"' in gradle,
    "versionCode 18": re.search(r"versionCode\s*=\s*18\b", gradle) is not None,
    "runtime version 1.02": 'private const val APP_VERSION = "1.02"' in main,
    "localization catalog version 1.02": strings.get("appVersion") == "1.02",
    "secondary localization catalogs have matching keys": locale_key_sets_match and len(locale_catalogs.get("en", {})) == 517,
    "Spanish README matches current README": (ROOT / "README_ES.md").read_text(encoding="utf-8") == (ROOT / "README.md").read_text(encoding="utf-8"),
    "resource bundle uses version-neutral name": "ps4_theme_studio_resources.zip" in main and (ROOT / "app/src/main/assets/ps4_theme_studio_resources.zip").is_file(),
    "Gradle rebuilds all native libraries": all(name in gradle_tasks for name in ("buildThemeAudioNative", "buildThemePkgNativeQ27", "buildThemeVagNative")) and "dependsOn(buildThemeAudioNative, buildThemePkgNativeQ27, buildThemeVagNative)" in gradle_tasks,
    "no persistent ATRAC9 log writer": "appendAt9Diagnostic" not in main and "atrac9_decoder.log" not in main,
    "PKG JNI success response omits diagnostic counters": "DEBUG_CANDIDATE" not in (ROOT / "app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp").read_text(encoding="utf-8"),
    "credits included": (ROOT / "CREDITS.md").is_file(),
    "third-party notices included": (ROOT / "THIRD_PARTY_NOTICES.md").is_file(),
    "GPL license included": (ROOT / "audio-engine/LICENSE-GPL-3.0.txt").is_file(),
    "LibAtrac9 MIT included": (ROOT / "LICENSES/LibAtrac9-MIT.txt").is_file(),
    "huntdown-vita MIT included": (ROOT / "LICENSES/huntdown-vita-MIT.txt").is_file(),
    "obsolete version verifiers removed": all(not (ROOT / "tools" / name).exists() for name in ("verify_0_2_1.py", "verify_0_2_3.py", "verify_0_2_4.py", "verify_0_2_5.py", "verify_0_2_6.py", "verify_0_3_0.py", "verify_0_3_1_audio_import.py", "verify_0_3_2_audio_converter.py", "verify_1_00.py", "verify_1_03.py")),
    "development backup tree removed": not (ROOT / "backups").exists(),
    "manual PKG dump utility removed": not (ROOT / "tests/pkg_special_entry_dump_main.cpp").exists() and not (ROOT / "tests/run_pkg_special_entry_dump.sh").exists(),
    "one-off Q19 audit utility removed": not (ROOT / "tests/pkg_candidate_q19_audit.cpp").exists() and not (ROOT / "tests/run_pkg_candidate_q19_audit.sh").exists(),
    "duplicate root signature self-test removed": not (ROOT / "pkg_header_signature.cpp").exists() and not (ROOT / "pkg_header_signature.h").exists() and not (ROOT / "run_pkg_header_signature_finalize_selftest.sh").exists(),
}
for name, ok in checks.items():
    print(("PASS" if ok else "FAIL") + " " + name)
if not all(checks.values()):
    raise SystemExit(1)
