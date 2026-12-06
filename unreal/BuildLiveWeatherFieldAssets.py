"""Generate the visual assets for the Dedicated test field without editing the test map."""

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))

from PreviewPlayableWeatherField import vegetation_assets
from PreviewSeasonalLeafMaterial import ROOT
from WeatherFieldEffects import precipitation_material, precipitation_mesh, snow_surface_material


def build():
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    names = (
        "MPC_Hornbeam_Trial", "M_FieldSharedLeaves", "SM_FieldPrecipitationCross",
        "M_FieldRainfall", "M_FieldSnowfall", "M_FieldSnowSurface",
        *(f"{prefix}_{index}" for index in range(3)
          for prefix in ("SM_FieldVegetation", "MI_FieldLeaves", "M_FieldWood")),
    )
    if not all(assets.does_asset_exist(f"{ROOT}/{name}") for name in names):
        vegetation_assets()
        precipitation_mesh()
        precipitation_material(False)
        precipitation_material(True)
        snow_surface_material()
    u.AutomationUtilsBlueprintLibrary.finish_all_asset_compilation()
    for name in names:
        assert assets.save_asset(f"{ROOT}/{name}", only_if_is_dirty=False), name
    u.log("CELEST_LIVE_WEATHER_ASSETS_READY")


if __name__ == "__main__":
    build()
