"""Build the separate brace, reload the VFX draft and capture review views."""
from pathlib import Path
import runpy
root=Path(__file__).parent
runpy.run_path(str(root/'BuildPhysicalBuffBrace.py'),run_name='__physical_brace_build__')
runpy.run_path(str(root/'UpdatePhysicalBuffReview.py'),run_name='__physical_brace_review__')
