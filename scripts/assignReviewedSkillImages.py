"""Compatibility entry point. Decisions live only in SkillImages/registry.json."""
import argparse
import subprocess
import sys
from pathlib import Path

parser=argparse.ArgumentParser()
parser.add_argument('--apply',action='store_true')
args=parser.parse_args()
if args.apply:
    subprocess.run([sys.executable,str(Path(__file__).with_name('skillImageRegistry.py')),'--refresh-sources'],check=True)
else:
    print('No changes. Use skillImageRegistry.py to reconcile the authoritative registry; --apply regenerates derived files without moving original images.')
