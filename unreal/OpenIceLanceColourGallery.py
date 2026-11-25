"""Display the nine pack colours on fully grown lances in the open Healer review.

Run from the Unreal console: py <absolute path to this file>.
The review host needs the pack's nine BaseColor textures under its original path.
"""
from pathlib import Path
import sys
import time

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CrystalLancePreview import CrystalLancePreview
from HealerIceReviewMaterials import PACK, ice

actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
world = editor.get_editor_world()
assert Path(u.Paths.project_dir()).resolve() == Path(__file__).resolve().parent / "FrontendApiHost"
assert any(a.get_actor_label().startswith("Eislanze") for a in actors.get_all_level_actors())
u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([PACK], True)
folder = "Eislanzen-Farbvergleich"
looks = [ice(f"M_LancePackColour_{n:02}", n, 3, .055, .88, opacity=(.85, .96))
         for n in range(1, 10)]
assert all(looks), "Missing pack colour texture"
# Only replace the generated comparison group when reopening the gallery.
for actor in actors.get_all_level_actors():
    if str(actor.get_folder_path()) == folder:
        actors.destroy_actor(actor)

center = u.Vector(-5000, 0, 350)
camera = center + u.Vector(0, -1870, 325)
facing = u.MathLibrary.find_look_at_rotation(center, camera)
label_material = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent")
plane = u.load_asset("/Engine/BasicShapes/Plane")
for row, count in enumerate((5, 4)):
    y, z = (240, 330) if row == 0 else (-170, 0)
    deck = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(center.x, y, z))
    deck.static_mesh_component.set_static_mesh(plane)
    deck.set_actor_scale3d(u.Vector(count*2.8, 3.6, 1))
    deck.set_folder_path(folder)
    deck.set_actor_label(f"Vergleichsboden {row+1}")
    for col in range(count):
        number = col+1+5*row
        origin = u.Vector(center.x + ((count-1)/2-col)*272, y, z)
        preview = CrystalLancePreview(actors, origin)
        preview.update(2.)
        for actor, _ in preview.crystals:
            actor.get_dynamic_mesh_component().set_material(0, looks[number-1])
            actor.set_actor_label(f"Eis {number:02} – {actor.get_actor_label()}")
            actor.set_folder_path(folder)
        for actor in (preview.bed.veins, preview.bed.base):
            actor.set_folder_path(folder)
        label = actors.spawn_actor_from_class(u.TextRenderActor, origin + u.Vector(0,-112,4))
        label.set_folder_path(folder)
        label.set_actor_label(f"Eisfarbe {number:02}")
        label.set_actor_rotation(facing, False)
        label.text_render.set_text(f"{number:02}")
        label.text_render.set_text_material(label_material)
        label.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        label.text_render.set_world_size(43)

actors.clear_actor_selection_set()
viewport = levels.get_active_viewport_config_key()
levels.set_level_viewport_fov(55., viewport)
editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
u.log("Ice colour gallery ready: nine numbered pack colours")
capture_path = Path(__file__).resolve().parents[1] / "tmp/healer-effect-review/eisfarben.png"
capture_at = time.monotonic() + 7
def capture(_dt):
    if time.monotonic() >= capture_at:
        u.unregister_slate_post_tick_callback(handle)
        if world == editor.get_editor_world():
            u.AutomationLibrary.take_high_res_screenshot(1600, 900, str(capture_path))
handle = u.register_slate_post_tick_callback(capture)
