"""Bake the selected Healer preview geometry and materials into runtime paths."""

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
import LightSwordMeshPreview
import LightSwordPreview
import TamingReviewMaterials
from OpenFreezeReview import ice_overlay


DIRECTORY = "/Game/Combat/VFX/HealerSkills"
LightSwordPreview.REVIEW = DIRECTORY
LightSwordMeshPreview.ASSET = f"{DIRECTORY}/SM_LightSwordAtlasContinuousReview"
TamingReviewMaterials.DIRECTORY = DIRECTORY

atlas = LightSwordPreview.sword_atlas()
blade = LightSwordPreview.sword_material()
field = LightSwordPreview.field_material()
ring = TamingReviewMaterials.ring_material()
wolf = TamingReviewMaterials.wolf_material()
mesh = LightSwordMeshPreview.sword_mesh()
mesh.set_material(0, blade)
freeze = ice_overlay(DIRECTORY, "M_FrozenSurface")
for asset in (atlas, blade, field, ring, wolf, mesh, freeze):
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False), asset
u.log("Healer sword and taming runtime assets baked.")
