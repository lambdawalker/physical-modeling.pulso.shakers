#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Load the two trusted Semilla bundles from an installation directory."""
from pathlib import Path
import subprocess
import sys

checker = Path(__file__).resolve().parents[1] / "Source/vendor/pulso/common/tools/check_vst3.py"
folder = Path(sys.argv[1])
version = (Path(__file__).resolve().parents[1] / "VERSION").read_text().strip()
subprocess.run([sys.executable, checker, "--load",
                folder / f"Semilla-{version}.vst3", folder / f"SemillaMulti-{version}.vst3"], check=True)
