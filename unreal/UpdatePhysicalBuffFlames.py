"""Reload the isolated physical draft and capture its flame structure."""
from pathlib import Path
import runpy
root=Path(__file__).parent
runpy.run_path(str(root/'StartPhysicalBuffReview.py'),run_name='__flames_start__')
runpy.run_path(str(root/'ReviewPhysicalBuffFlames.py'),run_name='__flames_review__')
