#!/usr/bin/env python3
"""Static regression checks for the theme color editor; optional theme.xml inputs are parsed too."""
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
KOTLIN = ROOT / "app/src/main/java/com/ps4theme/studio/MainActivity.kt"
source = KOTLIN.read_text(encoding="utf-8")
required = [
    '"COLORES DEL TEMA"', '"themecolor"', '"fontcolor"',
    '"fontshadowcolor"', '"focuscolor"', '"homescreen-dimmer"',
    '"functionscreen-dimmer"', '"titlename-dimmer"',
    'showThemePaletteDialog', 'showThemeColorPicker', 'updateThemeXmlTag',
    '#[0-9A-Fa-f]{8}', 'max = 255', 'theme.xml.backup',
]
missing = [item for item in required if item not in source]
if missing:
    raise SystemExit("Faltan elementos del editor: " + ", ".join(missing))

for name in sys.argv[1:]:
    path = Path(name)
    root = ET.parse(path).getroot()
    if root.tag != "theme":
        raise SystemExit(f"Raíz XML no válida: {path}")
    palette = root.findtext("themecolor")
    if palette is not None and (not palette.strip().isdigit() or not 0 <= int(palette.strip()) <= 7):
        raise SystemExit(f"themecolor fuera de rango en {path}: {palette}")
    for tag in ("fontcolor", "fontshadowcolor", "focuscolor", "homescreen-dimmer", "functionscreen-dimmer", "titlename-dimmer"):
        value = root.findtext(tag)
        if value is not None and not re.fullmatch(r"#[0-9A-Fa-f]{8}", value.strip()):
            raise SystemExit(f"ARGB inválido en {path}: {tag}={value}")
    print(f"OK XML: {path}")

print("OK editor: controles, campos ARGB, paleta, validación y guardado protegido presentes")
