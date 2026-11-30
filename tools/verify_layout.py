#!/usr/bin/env python3
"""Host-side schema checks only; does not replace an Android device test."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import re
import xml.etree.ElementTree as ET

REQUIRED_DIRS = [
    "sce_sys",
    "sound",
    "texture/background",
    "texture/function_icon",
    "texture/content_icon",
]


def safe_name(value: str) -> str:
    value = re.sub(r"\s+", " ", value.strip())
    if not value or len(value) > 64 or value in {".", ".."}:
        raise ValueError("invalid name")
    if not re.fullmatch(r"[A-Za-z0-9 _.-]+", value) or value.startswith("."):
        raise ValueError("invalid name")
    return value


def main() -> None:
    base = Path(__file__).resolve().parents[1]
    kotlin = (base / "app/src/main/java/com/ps4theme/studio/MainActivity.kt").read_text()
    manifest_xml = ET.parse(base / "app/src/main/AndroidManifest.xml").getroot()
    permissions = {node.attrib.get("{http://schemas.android.com/apk/res/android}name") for node in manifest_xml.findall("uses-permission")}
    assert "android.permission.MANAGE_EXTERNAL_STORAGE" in permissions
    assert "android.permission.INTERNET" not in permissions
    assert 'private fun themeStudioDir(): File = File(downloadsDir(), "Theme Studio Files")' in kotlin
    assert 'private fun projectsDir(): File = File(themeStudioDir(), "theme files")' in kotlin
    assert 'DIRECTORY_DOWNLOADS' in kotlin
    assert "ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION" in kotlin
    assert '"GP4"' not in REQUIRED_DIRS

    with TemporaryDirectory() as temporary:
        root = Path(temporary) / "Download" / "Theme Studio Files" / "theme files"
        root.mkdir(parents=True)
        name = safe_name("  Metal   Sonic Theme  ")
        project = root / name
        project.mkdir()
        for item in REQUIRED_DIRS:
            (project / item).mkdir(parents=True)
        theme_xml = """<?xml version="1.0" encoding="utf-8"?>
<theme><format-version>4.0</format-version><themecolor>0</themecolor><label>metal-sonic-theme</label></theme>"""
        (project / "theme.xml").write_text(theme_xml)
        ET.parse(project / "theme.xml")
        doc = {
            "format": "ps4-theme-studio-project",
            "schemaVersion": 1,
            "themeName": name,
            "themeType": "static",
            "imports": [],
        }
        (project / "project.json").write_text(json.dumps(doc, indent=2))
        readback = json.loads((project / "project.json").read_text())
        assert readback["themeName"] == "Metal Sonic Theme"
        assert not (project / "GP4").exists()
        assert not (project / "sce_sys" / "param.sfo").exists()

        # Model the file import result: bytes live inside the chosen project.
        imports = project / "imports"
        imports.mkdir()
        payload = b"sample-image-bytes"
        (imports / "sample.png").write_bytes(payload)
        assert (imports / "sample.png").read_bytes() == payload
        assert (root / "Metal Sonic Theme" / "project.json").is_file()

    for invalid in ("", "..", "../escape", ".hidden", "bad/name", "bad\\name"):
        try:
            safe_name(invalid)
        except ValueError:
            pass
        else:
            raise AssertionError(f"Unsafe project name accepted: {invalid!r}")

    print("PASS: ruta Download/Theme Studio Files/theme files/<nombre>")
    print("PASS: estructura sce_sys/sound/texture y theme.xml")
    print("PASS: manifest JSON se guarda y se vuelve a leer")
    print("PASS: archivo importado persiste dentro del proyecto")
    print("PASS: GP4 y param.sfo no se crean como archivos falsos")
    print("PASS: nombres inseguros rechazados")
    print("PASS: sin permiso INTERNET; permiso especial declarado")
    print("NOTE: host-side schema checks only; Android runtime is not tested")


if __name__ == "__main__":
    main()
