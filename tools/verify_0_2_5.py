#!/usr/bin/env python3
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt").read_text(encoding="utf-8")
GRADLE = (ROOT / "app/build.gradle.kts").read_text(encoding="utf-8")
MANIFEST = (ROOT / "app/src/main/AndroidManifest.xml").read_text(encoding="utf-8")
ASSETS = ROOT / "app/src/main/assets/original_creator"

function_files = ["notification", "friend", "community", "event", "message", "party", "trophy", "setting", "power"]
content_files = ["browser", "disc", "discoverlay", "folder", "gallery", "library", "livefromps", "shareplay", "tvvideo", "usbmusic"]
checks = {
    "current versionCode 11": "versionCode = 11" in GRADLE,
    "current versionName 0.3.2-audio-converter-alpha": 'versionName = "0.3.2-audio-converter-alpha"' in GRADLE,
    "runtime app version synchronized": 'APP_VERSION = "0.3.2-audio-converter-alpha"' in MAIN,
    "backgrounds use PS4 filenames": 'fileName = "homescreen"' in MAIN and 'fileName = "functionscreen"' in MAIN,
    "function slots include all nine expected keys": all(f'"function_{name}"' in MAIN for name in function_files),
    "function icons use exact PS4 filenames": all(f'fileName = "{name}"' in MAIN for name in function_files),
    "function base icons 128x128": '"128 × 128 px + variante _glow 152 × 152 px", 128, 128' in MAIN,
    "function glow icons 152x152": 'alternateSuffix = "_glow", alternateWidth = 152, alternateHeight = 152' in MAIN,
    "function alternate variants read back and verify": "verifySavedPng(alternateFile, target.alternateWidth, target.alternateHeight)" in MAIN,
    "content slots include ten MIMI names": all(f'fileName = "{name}"' in MAIN for name in content_files),
    "content primary output 512x512": '"512 × 512 px + variante 660 × 660 px", 512, 512' in MAIN,
    "content alternate output 660x660": "alternateWidth: Int = 660" in MAIN and 'if (create660Variant) "_4k" else null' in MAIN,
    "disc and discoverlay grouped in single preview tile": 'Triple("disc", "Disco · 2 capas", "content_disc")' in MAIN and 'if (assetKey == "content_disc") showDiscAssetChoice()' in MAIN,
    "disc pair chooser exposes both actual files": '"Icono del disco (disc.png)"' in MAIN and '"Capa sobre el disco (discoverlay.png)"' in MAIN,
    "Community and Event remain editable": 'Cambiar Comunidades' in MAIN and 'Cambiar Eventos' in MAIN,
    "screenshot row order keeps fixed profile after Party": (lambda part: part.index('if (key == "function_party")') < part.index('fixedFunctionItem("Perfil"'))(MAIN[MAIN.index("// Function Preview follows the supplied PS4 screenshot"):]),
    "store and profile are visual-only": "not custom-theme icon slots" in MAIN,
    "menu row evenly distributes items": "LinearLayout.LayoutParams(0, dp(62), 1f)" in MAIN and "isFillViewport = true" in MAIN,
    "selected label remains under selected icon": 'if (selected && !compact)' in MAIN and 'label(title, 8, Color.WHITE, true)' in MAIN,
    "background resize and PNG verification retained": "verifySavedPng(primaryFile, target.outputWidth, target.outputHeight)" in MAIN and "bounds.outWidth != bitmap.width" in MAIN,
    "Android image-only picker retained": "MediaStore.ACTION_PICK_IMAGES" in MAIN and 'type = "image/*"' in MAIN,
    "project storage path retained": '"Themes Files"' in MAIN,
    "no INTERNET permission": "android.permission.INTERNET" not in MANIFEST,
    "MIMI slot report present": (ROOT / "docs/MIMI_ICON_SLOTS_ES.md").is_file(),
    "function source assets present": all((ASSETS / "02_iconos_menu_100" / f"imageList3_{i:02d}.png").is_file() for i in range(9)),
    "content source assets present": all((ASSETS / "01_iconos_funcion_128" / f"imageList1_{i:02d}.png").is_file() for i in range(10)),
}
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
print(f"\n{sum(checks.values())}/{len(checks)} checks passed")
sys.exit(0 if all(checks.values()) else 1)
