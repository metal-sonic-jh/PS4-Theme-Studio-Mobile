from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt"
BUILD = ROOT / "app/build.gradle.kts"
README = ROOT / "README_ES.md"
CHANGELOG = ROOT / "CHANGELOG_0.3.1_AUDIO_IMPORT_ES.md"

main = MAIN.read_text(encoding="utf-8")
build = BUILD.read_text(encoding="utf-8")
readme = README.read_text(encoding="utf-8")
changelog = CHANGELOG.read_text(encoding="utf-8")

checks = {
    "music_at9_target": '"bgm_home.at9", "at9", true' in main,
    "cursor_vag_target": '"se_cursor.vag", "vag"' in main,
    "decide_vag_target": '"se_decide.vag", "vag"' in main,
    "cancel_vag_target": '"se_cancel.vag", "vag"' in main,
    "four_independent_pickers": all(x in main for x in ["PICK_AUDIO_AT9", "PICK_VAG_CURSOR", "PICK_VAG_DECIDE", "PICK_VAG_CANCEL"]),
    "at9_container_validation": all(x in main for x in ['"RIFF"', '"WAVE"', '"fmt "', '"data"', "0xfffe"]),
    "vag_signature_validation": all(x in main for x in ['"KVAG"', '"VAGp"']),
    "music_xml_enable_disable": "setHomeMusicEnabled(project, true)" in main and "setHomeMusicEnabled(project, false)" in main,
    "prepared audio import retained alongside native converter": "NativeAudioEngine.isAvailable()" in main and "launchSoundPicker(target)" in main,
    "native KVAG converter restored": "startAudioConversion" in main and "showAudioImportOptions" in main,
    "current version_code_11": "versionCode = 11" in build,
    "current version_name_0_3_2": 'versionName = "0.3.2-audio-converter-alpha"' in build,
    "docs_match_combined_workflow": all(x in readme for x in ["bgm_home.at9", "se_cursor.vag", "se_decide.vag", "se_cancel.vag", "VAG → AT9"]),
    "changelog_present": "Importación de audio preparado" in changelog,
}

failed = [name for name, passed in checks.items() if not passed]
for name, passed in checks.items():
    print(f"{'PASS' if passed else 'FAIL'}  {name}")
print(f"\n{len(checks) - len(failed)}/{len(checks)} checks passed")
if failed:
    raise SystemExit(1)
