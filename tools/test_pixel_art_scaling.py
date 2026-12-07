#!/usr/bin/env python3
"""Reference math checks for the integer-multiplier pixel-art crop policy."""
from __future__ import annotations

import math


def plan_pixel_art(available_width: int, available_height: int,
                   target_width: int, target_height: int) -> tuple[int, int, int]:
    """Return whole-pixel crop width/height and the largest uniform integer scale."""
    if min(available_width, available_height, target_width, target_height) <= 0:
        raise ValueError("All dimensions must be positive")
    target_aspect = target_width / target_height
    candidates: list[tuple[int, int]] = []
    height_at_width = math.floor(available_width / target_aspect)
    if 1 <= height_at_width <= available_height:
        candidates.append((available_width, height_at_width))
    width_at_height = math.floor(available_height * target_aspect)
    if 1 <= width_at_height <= available_width:
        candidates.append((width_at_height, available_height))
    crop_width, crop_height = min(
        candidates or [(available_width, available_height)],
        key=lambda item: (
            abs(math.log((item[0] / item[1]) / target_aspect)),
            -(item[0] * item[1]),
        ),
    )
    multiplier = max(0, math.floor(min(
        target_width / crop_width,
        target_height / crop_height,
    )))
    return crop_width, crop_height, multiplier


def main() -> None:
    cases = [
        (100, 100, 512, 512, (100, 100, 5)),
        (320, 180, 1920, 1080, (320, 180, 6)),
        (200, 100, 1920, 1080, (177, 100, 10)),
        (8, 5, 1920, 1080, (8, 5, 216)),
        (768, 960, 768, 960, (768, 960, 1)),
    ]
    for sw, sh, tw, th, expected in cases:
        actual = plan_pixel_art(sw, sh, tw, th)
        assert actual == expected, f"{sw}x{sh} -> {tw}x{th}: {actual} != {expected}"
        cw, ch, scale = actual
        assert cw * scale <= tw and ch * scale <= th
        print(f"PASS: {sw}x{sh} -> {tw}x{th}: crop={cw}x{ch}, scale=×{scale}, "
              f"draw={cw * scale}x{ch * scale}")
    print(f"RESULT=PASS ({len(cases)}/{len(cases)})")


if __name__ == "__main__":
    main()
