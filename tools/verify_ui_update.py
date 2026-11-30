#!/usr/bin/env python3
"""Compatibility entry point: run the current 0.2.5 UI regression checks."""
from pathlib import Path
import runpy
runpy.run_path(str(Path(__file__).with_name("verify_0_2_5.py")), run_name="__main__")
