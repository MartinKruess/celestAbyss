"""Build or open the Ritualist and Bloodmage skill gallery in Unreal Editor."""

import json
import sys
import time
from pathlib import Path

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))

from ClassEffectReview import STANDARD_COMPANION_SKILLS
from OpenDruidEffectReview import COLUMNS, STEP_Y, build


MAP = "/Game/Combat/Previews/L_RitualistEffectReview"
STATION_TAG = "CelestRitualistEffectStation"


def active_skills():
    lineages = json.loads((ROOT / "data/class-lineages.json").read_text(encoding="utf-8"))
    lineage = next(row for row in lineages if row["key"] == "ritualist")
    aliases = set(lineage["baseAliases"]) | set(lineage["advancedAliases"])
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    return sorted(
        (row for row in catalog if row["type"] != "passive"
         and row["nr"] not in STANDARD_COMPANION_SKILLS
         and aliases.intersection(row["charClass"])),
        key=lambda row: row["nr"],
    )


def open_review(capture=False):
    skills = active_skills()
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    camera = u.Vector(0, -1410, 2450)
    center = u.Vector(0, ((len(skills) - 1) // COLUMNS) * STEP_Y / 2, 35)
    rotation = u.MathLibrary.find_look_at_rotation(camera, center)
    exists = u.get_editor_subsystem(u.EditorAssetSubsystem).does_asset_exist(MAP)
    if not exists:
        assert levels.new_level(MAP), MAP
        captions = {row["nr"]: ("Effektvorschau offen", (255, 215, 151)) for row in skills}
        build(actors, skills, camera, station_tag=STATION_TAG,
              folder_name="Ritualist- und Blutmagier-Skills", captions=captions)
    elif editor.get_editor_world().get_name() != MAP.rsplit("/", 1)[1]:
        assert levels.load_level(MAP), MAP

    stations = {}
    for actor in actors.get_all_level_actors():
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if tags and tags[0] == STATION_TAG:
            number = int(tags[1])
            assert number not in stations, f"Doppelte Station {number}"
            stations[number] = actor.get_actor_location().to_tuple()
    assert stations.keys() == {row["nr"] for row in skills}, "Stationen passen nicht zum Skillkatalog"

    editor.set_level_viewport_camera_info(camera, rotation)
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(66, viewport)
    if not exists:
        assert levels.save_current_level(), MAP

    report = ROOT / "tmp/ritualist-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({"map": MAP, "stations": [
        {"number": row["nr"], "name": row["skillName_de"], "type": row["type"],
         "position": stations[row["nr"]]} for row in skills
    ]}, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log(f"RITUALIST_GALLERY_READY stations={len(stations)}")

    if capture:
        started = time.monotonic()

        def capture_overview(_delta):
            if time.monotonic() - started >= 4:
                u.unregister_slate_post_tick_callback(handle)
                u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(report / "overview.png"))

        handle = u.register_slate_post_tick_callback(capture_overview)


if __name__ == "__main__":
    open_review(capture="-CelestCaptureRitualistReview" in u.SystemLibrary.get_command_line())
