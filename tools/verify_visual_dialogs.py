#!/usr/bin/env python3
"""Static checks for palette-aware native dialogs in PS4 Theme Studio Mobile 1.00."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
main_path = root / "app/src/main/java/com/ps4theme/studio/MainActivity.kt"
main = main_path.read_text(encoding="utf-8")

checks = {
    "localized_builder_overrides_show": "override fun show(): AlertDialog" in main and "styleAppDialog(dialog)" in main,
    "language_picker_uses_shared_dialog_builder": "private fun showLanguagePicker" in main and "val builder = dialogBuilder().setTitle" in main,
    "image_crop_uses_shared_dialog_builder": "private fun showImageCropDialog" in main and "dialogBuilder()\n            .setTitle(title)" in main,
    "dialog_uses_selected_palette_background": "Color.red(p.background)" in main and "Color.green(p.background)" in main and "Color.blue(p.background)" in main,
    "dialog_respects_custom_background_alpha": "Color.alpha(p.background) * opacityPercent / 100" in main,
    "dialog_respects_card_opacity_setting": "preferences().getInt(KEY_CARD_OPACITY, 90).coerceIn(45, 100)" in main,
    "dialog_border_uses_palette_stroke": "setStroke(dp(1), p.stroke)" in main,
    "dialog_title_and_message_use_palette_text": 'getIdentifier("alertTitle", "id", "android")' in main and "android.R.id.message" in main,
    "dialog_buttons_use_palette_accent": "getButton(AlertDialog.BUTTON_POSITIVE)?.setTextColor(p.accent)" in main,
    "choice_list_uses_palette_colors": "setBackgroundColor(dialogBackground)" in main and "checkMarkTintList = ColorStateList.valueOf(p.accent)" in main,
    "crop_zoom_uses_palette_accent": "progressTintList = ColorStateList.valueOf(palette().accent)" in main and "thumbTintList = ColorStateList.valueOf(palette().accent)" in main,
}
failed = [name for name, ok in checks.items() if not ok]
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}  {name}")
print(f"\n{len(checks) - len(failed)}/{len(checks)} checks passed")
if failed:
    sys.exit(1)
