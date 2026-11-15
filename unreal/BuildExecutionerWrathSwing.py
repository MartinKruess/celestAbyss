"""Build the separate Executioner's Wrath motion study."""
from pathlib import Path

builder = Path(__file__).with_name("BuildGreataxeSchmetterschlag.py")
exec(compile(builder.read_text(encoding="utf-8"), str(builder), "exec"),
     {"__file__": str(builder), "EXECUTIONER_PREVIEW": True})
