"""Open the 09/01 lance colour study in the current Healer review world."""
from pathlib import Path
from collections import defaultdict
import importlib
import sys
import time

import unreal as u

root = Path(__file__).resolve().parent
sys.path.insert(0, str(root))
import CrystalLancePreview
from HealerIceReviewMaterials import EDIT, connect, expression, ice, output


def mark_creases(mesh, vertices, faces):
    normals, neighbors = [], defaultdict(list)
    for face_id, face in enumerate(faces):
        a,b,c = (vertices[i] for i in face)
        normal = (b-a).cross(c-a)
        normals.append(normal / max(.00001, normal.length()))
        for i in range(3):
            edge = tuple(sorted((face[(i+1)%3], face[(i+2)%3])))
            neighbors[edge].append(face_id)

    uv = u.GeometryScript_UVs
    uv.set_num_uv_sets(mesh, 2)
    for fid, face in enumerate(faces):
        scores = []
        for i in range(3):
            edge = tuple(sorted((face[(i+1)%3], face[(i+2)%3])))
            other = next(index for index in neighbors[edge] if index != fid)
            scores.append(1 - normals[fid].dot(normals[other]))
        corner = scores.index(max(scores))
        p,a,b = [vertices[face[(corner+k)%3]] for k in range(3)]
        strength = min(1., max(0., (scores[corner]-.07)*3))
        if min(a.z,b.z) < 4:
            strength = 0.
        altitude = (p-a).cross(b-a).length() / max(.001,(b-a).length())
        # build_mesh supplies Unreal with winding (0,2,1). U is the
        # distance in cm from the chosen crease, V its angular strength.
        coords = [u.Vector2D(altitude if j == corner else 0.,strength) for j in (0,2,1)]
        uv.set_mesh_triangle_u_vs(mesh, 1, fid, u.GeometryScriptUVTriangle(*coords),
                                  fid < len(faces)-1)


def glint_material():
    mat = ice("M_LancePack09FacetSheen", 9, 3, .055, .88, opacity=(.85,.96))
    prop = u.MaterialProperty.MP_EMISSIVE_COLOR
    base = EDIT.get_material_property_input_node(mat, prop)
    if base.get_name().startswith("MaterialExpressionCustom"):
        return mat
    uv = expression(mat, u.MaterialExpressionTextureCoordinate, -550, 950, coordinate_index=1)
    sheen = expression(mat, u.MaterialExpressionCustom, 500, 950,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                       code="return Base + float3(.89,.96,1.) * .42 * Edge.y * (1.-smoothstep(.05,1.05,Edge.x));")
    pins = []
    for name in ("Base","Edge"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    sheen.set_editor_property("inputs", pins)
    connect(base, sheen, "Base")
    connect(uv, sheen, "Edge")
    output(sheen, prop)
    EDIT.recompile_material(mat)
    return mat


assert Path(u.Paths.project_dir()).resolve() == root/"FrontendApiHost"
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert any(a.get_actor_label().startswith("Eislanze") for a in actors.get_all_level_actors())
folder = "Eislanze 09 mit Seitenkristallen 01"
for actor in actors.get_all_level_actors():
    if str(actor.get_folder_path()) == folder:
        actors.destroy_actor(actor)
origin = u.Vector(-7000, 0, 0)
deck = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
deck.set_folder_path(folder)
deck.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
deck.set_actor_scale3d(u.Vector(8, 8, 1))
preview = importlib.reload(CrystalLancePreview).CrystalLancePreview(actors, origin)
preview.update(2.)
side = ice("M_LancePackColour_01", 1, 3, .055, .88, opacity=(.85,.96))
assert side
for actor in [a for a,_ in preview.crystals] + [preview.bed.veins, preview.bed.base]:
    actor.set_folder_path(folder)
for actor,_ in preview.crystals[1:]:
    actor.get_dynamic_mesh_component().set_material(0, side)
main = preview.crystals[0][0].get_dynamic_mesh_component()
mark_creases(main.get_dynamic_mesh(), *preview.main_geometry)
main.set_material(0, glint_material())
actors.clear_actor_selection_set()
center = origin + u.Vector(-10,0,143)
camera = center + u.Vector(75,-700,100)
editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera,center))
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
levels.set_level_viewport_fov(56.,levels.get_active_viewport_config_key())
path = str(root.parent / "tmp/healer-effect-review/eislanze-09-01.png")
capture_at = time.monotonic()+5
def capture(_dt):
    if time.monotonic() >= capture_at:
        u.unregister_slate_post_tick_callback(handle)
        u.AutomationLibrary.take_high_res_screenshot(1440,900,path)
handle = u.register_slate_post_tick_callback(capture)
