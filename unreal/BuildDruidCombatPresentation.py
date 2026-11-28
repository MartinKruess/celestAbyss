"""Bake the reviewed Druid materials into the runtime host."""

from pathlib import Path
import sys

import unreal as u


HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from LordOfElementsPreview import element_surface, fire_aura_surface, gust_surface as element_gust, stone_surface
from ManaExplosionPreview import mana_surface
from VacuumImpulseDomePreview import shell_surface
from WindShacklesPreview import gust_surface, intake_surface, wind_surface


assert Path(u.Paths.project_dir()).resolve() == HERE / "FrontendApiHost"
destination = "/Game/Combat/VFX/DruidSkills"
assets = u.EditorAssetLibrary
asset_tools = u.AssetToolsHelpers.get_asset_tools()
for name, author in (
    ("M_DruidShacklesFlow", wind_surface), ("M_DruidShacklesGust", gust_surface),
    ("M_DruidShacklesIntake", intake_surface), ("M_DruidManaExplosion", mana_surface),
    ("M_DruidVacuum", shell_surface), ("M_DruidElementsFlow", element_surface),
    ("M_DruidElementsFire", fire_aura_surface), ("M_DruidElementsGust", lambda target: element_gust(None, target)),
    ("M_DruidElementsStone", stone_surface),
):
    path = f"{destination}/{name}"
    material = (assets.load_asset(path) if assets.does_asset_exist(path) else
                asset_tools.create_asset(name, destination, u.Material, u.MaterialFactoryNew()))
    assert material, path
    u.MaterialEditingLibrary.delete_all_material_expressions(material)
    author(material)
    assert assets.save_loaded_asset(material, False), path
u.log("DRUID_COMBAT_PRESENTATION_BAKE_OK")
