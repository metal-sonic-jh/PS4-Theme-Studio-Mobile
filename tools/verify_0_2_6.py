#!/usr/bin/env python3
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
main = (root / 'app/src/main/java/com/ps4theme/studio/MainActivity.kt').read_text(encoding='utf-8')
gradle = (root / 'app/build.gradle.kts').read_text(encoding='utf-8')
checks = {
    'current versionCode 11': 'versionCode = 11' in gradle,
    'current versionName 0.3.2-audio-converter-alpha': 'versionName = "0.3.2-audio-converter-alpha"' in gradle,
    'runtime version synchronized': 'APP_VERSION = "0.3.2-audio-converter-alpha"' in main,
    'function preview is initial view': 'private var previewMode: String = "functions"' in main,
    'reference order is explicit': all(x in main for x in [
        'Triple("notification", "Notificaciones", "function_notification")',
        'Triple("friend", "Amigos", "function_friend")',
        'Triple("message", "Mensajes", "function_message")',
        'Triple("party", "Party", "function_party")',
        'Triple("trophy", "Trofeos", "function_trophy")',
        'Triple("setting", "Ajustes", "function_setting")',
        'Triple("power", "Alimentación", "function_power")']),
    'Store and Profile placed in correct positions': main.index('fixedFunctionItem("PlayStation Store"', main.index('// Function Preview follows the supplied PS4 screenshot')) < main.index('visibleFunctionItems().forEach', main.index('// Function Preview follows the supplied PS4 screenshot')) < main.index('fixedFunctionItem("Perfil"', main.index('// Function Preview follows the supplied PS4 screenshot')),
    'row uses proportional nine-slot distribution': 'LinearLayout.LayoutParams(0, dp(62), 1f)' in main,
    'row is positioned within the screen area': 'topMargin = (height * 0.57f).toInt()' in main,
    'selected Settings icon is enlarged': 'selected -> dp(36)' in main,
    'selected label is attached to selected icon': 'if (selected && !compact)' in main and 'label(title, 8, Color.WHITE, true)' in main,
    'bundled asset paths normalized': 'assetName.replace(Regex("^(original_creator/)+"), "")' in main,
    'function icon keys preserve 0.2.5 project compatibility': all(f'"function_{k}"' in main for k in ['notification','friend','message','party','trophy','setting','power']),
    'image resize verification retained': 'verifySavedPng(primaryFile, target.outputWidth, target.outputHeight)' in main,
    'offline app retained': 'android.permission.INTERNET' not in (root/'app/src/main/AndroidManifest.xml').read_text(encoding='utf-8'),
}
for name, ok in checks.items(): print(f"{'PASS' if ok else 'FAIL'}: {name}")
print(f'\n{sum(checks.values())}/{len(checks)} checks passed')
sys.exit(0 if all(checks.values()) else 1)
