#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Load the two trusted Semilla bundles from an installation directory."""
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[1]
checker = repo / "Source/vendor/pulso/common/tools/check_vst3.py"
subprocess.run([sys.executable, checker, "--load", "--product-dir", repo, sys.argv[1]], check=True)
