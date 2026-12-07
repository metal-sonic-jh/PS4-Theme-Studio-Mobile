#!/usr/bin/env python3
"""Run the current PS4 Theme Studio Mobile 1.02 release checks."""
from pathlib import Path
import runpy

runpy.run_path(str(Path(__file__).with_name("verify_release_1_02.py")), run_name="__main__")
