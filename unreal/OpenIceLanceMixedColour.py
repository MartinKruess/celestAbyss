"""Open the 09/01 lance colour study in the current Healer review world."""
from pathlib import Path
import importlib
import sys
import time

import unreal as u

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root))
import CrystalLancePreview
from HealerIceReviewMaterials import PACK
from IceLanceFacetMaterials import depth_ice, mark_creases


assert Path(u.Paths.project_dir()).resolve() == root/"FrontendApiHost"
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert any(a.get_actor_label().startswith("Eislanze") for a in actors.get_all_level_actors())
folder = "Eislanze 09 mit Seitenkristallen 01"
u.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([PACK],True)
growth = "--growth-05" in sys.argv
compare_05 = "--05" in sys.argv or growth
looks = {n:depth_ice(n, main=n==9) for n in (1,8,5,9)}
samples = [(looks[n], f"{n:02}") for n in (1,8,5)]
if compare_05:
    samples = [(depth_ice(5, own_surface=True), "05 / Struktur 05"),
               (looks[5], "05 / Struktur 01")]
if growth:
    samples = samples[:1]
for actor in actors.get_all_level_actors():
    if str(actor.get_folder_path()) == folder:
        actors.destroy_actor(actor)
origin = u.Vector(-7000, 0, 0)
deck = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
deck.set_folder_path(folder)
deck.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
deck.set_actor_scale3d(u.Vector(12, 6, 1))
preview_class = importlib.reload(CrystalLancePreview).CrystalLancePreview
for index, (side_material, caption) in enumerate(samples):
    point = origin + u.Vector(((len(samples)-1)/2-index)*290,0,0)
    if growth:
        point = origin + u.Vector(145, 0, 0)
    preview = preview_class(actors,point)
    preview.update(2.)
    for actor in [a for a,_ in preview.crystals]+[preview.bed.veins,preview.bed.base]:
        actor.set_folder_path(folder)
    main = preview.crystals[0][0].get_dynamic_mesh_component()
    mark_creases(main.get_dynamic_mesh(),*preview.main_geometry)
    main.set_material(0,looks[9])
    for actor,_ in preview.crystals[1:]:
        actor.get_dynamic_mesh_component().set_material(0,side_material)
    label = actors.spawn_actor_from_class(u.TextRenderActor,point+u.Vector(0,-109,1))
    label.set_folder_path(folder)
    label.set_actor_rotation(u.Rotator(yaw=-90),False)
    label.text_render.set_text(caption)
    label.text_render.set_world_size(19 if compare_05 else 27)
    label.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
actors.clear_actor_selection_set()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
levels.set_level_viewport_fov(55.,levels.get_active_viewport_config_key())
outdir = root.parent/"tmp/healer-effect-review"
# Probe the same sample from both sides and the front before leaving the gallery visible.
target = origin + u.Vector(285,0,95)
overview = origin + u.Vector(0,0,143)
shots = [(target,u.Vector(-320,-470,110),"links"),(target,u.Vector(320,-470,110),"rechts"),
         (target,u.Vector(0,-510,75),"vorn"),(overview,u.Vector(0,-1070,100),"vergleich")]
if compare_05:
    target = origin + u.Vector(145,0,100)
    shots = [(target,u.Vector(-225,-410,95),"05-links"),
             (target,u.Vector(180,-410,80),"05-rechts"),
             (overview,u.Vector(0,-840,100),"05-vergleich")]
def set_view(shot):
    center,offset,_ = shot
    editor.set_level_viewport_camera_info(center+offset,u.MathLibrary.find_look_at_rotation(center+offset,center))
def capture_series():
    index = 0
    pending = False
    due = time.monotonic()+6
    def tick(_dt):
        nonlocal due,index,pending
        if time.monotonic()<due:
            return
        if pending:
            index += 1
            if index == len(shots):
                u.unregister_slate_post_tick_callback(handle)
                return
            set_view(shots[index])
        else:
            filename = outdir/f"eisfacetten-{shots[index][2]}.png"
            u.AutomationLibrary.take_high_res_screenshot(1440,900,str(filename))
        pending = not pending
        due = time.monotonic()+1.2
    handle = u.register_slate_post_tick_callback(tick)
if growth:
    center = point + u.Vector(0, 0, 143)
    set_view((center, u.Vector(0, -600, 85), ""))
    def animate_chosen(lance, directory):
        started = time.monotonic()
        ages = (1., 1.5, 2.)
        captured = set()
        def tick(_dt):
            if not u.SystemLibrary.is_valid(lance.crystals[0][0]):
                u.unregister_slate_post_tick_callback(handle)
                return
            elapsed = time.monotonic() - started
            stage = int(elapsed / 3)
            if stage < len(ages):
                lance.update(ages[stage])
                if stage not in captured and elapsed % 3 > 1:
                    captured.add(stage)
                    path = directory / f"eislanze-05-wachstum-{stage+1}.png"
                    u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(path))
            else:
                lance.update((elapsed - 9) % (lance.active_seconds + 1))
        handle = u.register_slate_post_tick_callback(tick)
    animate_chosen(preview, outdir)
else:
    set_view(shots[0])
    capture_series()
