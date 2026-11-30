#!/usr/bin/env python3
"""Compatibility entry point for the current 1.00 source regression checks."""
from pathlib import Path
import runpy
runpy.run_path(str(Path(__file__).with_name("verify_1_00.py")), run_name="__main__")
