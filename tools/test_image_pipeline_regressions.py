#!/usr/bin/env python3
"""Static and host-side regression checks for the shared Android image pipeline."""
from __future__ import annotations
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt").read_text(encoding="utf-8")
checks: list[tuple[str, bool]] = []
def check(name: str, condition: bool) -> None:
    checks.append((name, bool(condition)))

# Model the crop rectangle's lower/upper bounds, including degenerate 1px images.
def safe_axis(start: float, end: float, extent: int) -> tuple[float, float]:
    if extent <= 0:
        raise ValueError("invalid extent")
    left = min(max(start, 0.0), float(extent - 1))
    right = min(max(end, left + 1.0), float(extent))
    return left, right

for extent in (1, 2, 16, 512):
    for start, end in ((0.0, float(extent)), (float(extent), float(extent)),
                       (-100.0, -50.0), (float(extent - 1), float(extent))):
        left, right = safe_axis(start, end, extent)
        check(f"crop bounds valid for extent={extent}, start={start}, end={end}",
              0 <= left < extent and left + 1 <= right <= extent)

check("cropRect clamps left/top to extent-1 before coerceIn", "val maxLeft = (bitmap.width - 1).toFloat()" in MAIN and "val maxTop = (bitmap.height - 1).toFloat()" in MAIN)
check("cropRect validates finite positive scale", "require(scale.isFinite() && scale > 0f)" in MAIN)
check("viewport offset constraints avoid inverted ranges", "if (sw <= width) centerX else offsetX.coerceIn(width - sw, 0f)" in MAIN and "if (sh <= height) centerY else offsetY.coerceIn(height - sh, 0f)" in MAIN)
check("gallery decoder validates target and source file", "require(targetWidth > 0 && targetHeight > 0)" in MAIN and "if (!file.isFile || file.length() <= 0L)" in MAIN)
check("gallery decoder caps memory for extreme panoramas", "val maxDecodedPixels = 12_000_000L" in MAIN and "originalWidth.toLong() / sample" in MAIN)
check("confirm handler catches runtime processing errors", "catch (e: Exception)" in MAIN and "No se pudo procesar el recorte" in MAIN)
check("confirm handler handles low-memory failures", "catch (e: OutOfMemoryError)" in MAIN)
check("crop extraction rounds outward and clamps to valid pixel bounds", "kotlin.math.ceil(crop.right).toInt().coerceIn(left + 1, source.width)" in MAIN and "kotlin.math.ceil(crop.bottom).toInt().coerceIn(top + 1, source.height)" in MAIN)
check("pixel-art primary output keeps nearest-neighbour filtering disabled", "renderPixelPerfectCrop(source, crop, targetWidth, targetHeight)" in MAIN and "isFilterBitmap = false" in MAIN)
check("non-integer alternate slots use nearest-neighbour fit/contain", "512→660 and 128→152" in MAIN and "RectF(left, top, left + drawWidth, top + drawHeight), pixelPaint" in MAIN)
check("ICON0 and PIC1 use the shared crop dialog", '"Encuadrar ICON0"' in MAIN and '"Encuadrar PIC1"' in MAIN and "showImageCropDialog(" in MAIN)
check("theme resource crops and phone wallpaper use the shared crop dialog", "importThemeAsset" in MAIN and '"Encuadrar fondo del teléfono"' in MAIN)
check("PNG writer verifies exact output dimensions", "verifySavedPng(outputTemp, width, height)" in MAIN and "verifySavedPng(previewTemp, width, height)" in MAIN)

failed = [name for name, passed in checks if not passed]
for name, passed in checks:
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
print(f"RESULT={'FAIL' if failed else 'PASS'} ({len(checks)-len(failed)}/{len(checks)})")
raise SystemExit(1 if failed else 0)
