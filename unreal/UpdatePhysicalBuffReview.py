"""Reload the editable physical draft and capture review images."""
import runpy
from pathlib import Path
root=Path(__file__).parent
runpy.run_path(str(root/'StartPhysicalBuffReview.py'),run_name='__physical_update__')
runpy.run_path(str(root/'ReviewPhysicalBuff.py'),run_name='__physical_views__')
