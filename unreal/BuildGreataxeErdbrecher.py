"""Build the separate Erdbrecher jump-strike review assets."""
from pathlib import Path

builder = Path(__file__).with_name("BuildGreataxeSchmetterschlag.py")
exec(compile(builder.read_text(encoding="utf-8"), str(builder), "exec"),
     {"__file__": str(builder), "EARTHBREAKER_PREVIEW": True})
