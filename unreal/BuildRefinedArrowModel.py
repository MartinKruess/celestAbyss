"""Create the close-view arrow without overwriting the original prototype."""
import runpy
from pathlib import Path
runpy.run_path(str(Path(__file__).with_name('BuildArrowModel.py')),init_globals={'ARROW_REFINED':True},run_name='__main__')
