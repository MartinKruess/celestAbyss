"""Capture the new brace during its actual hold and both small steps."""
from pathlib import Path
import runpy
runpy.run_path(str(Path(__file__).with_name('ReviewPhysicalBuff.py')),run_name='__brace_views__')
