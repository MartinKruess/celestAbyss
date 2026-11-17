"""Regenerate only the backed-up self-buff draft and refresh its visual review."""
import runpy
from pathlib import Path
root = Path(__file__).parent
runpy.run_path(str(root/'BuildSelfBuffGesture.py'),run_name='__self_buff_authoring__')
runpy.run_path(str(root/'ReviewSelfBuffGesture.py'),run_name='__self_buff_review__')
