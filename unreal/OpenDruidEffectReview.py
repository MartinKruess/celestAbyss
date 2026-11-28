"""Open the saved Druid effect gallery and play the shared effect previews in the editor."""

import json
import sys
import time
from pathlib import Path

import unreal as u


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))

from ClassEffectReview import STANDARD_COMPANION_SKILLS
from EnergyStrikePreview import EnergyStrikePreview, FINISH as ENERGY_FINISH
from EtherRainPreview import EtherRainPreview
from IceVinesPreview import IceVinesPreview, FINISH as VINES_FINISH
from LordOfElementsPreview import LordOfElementsPreview
from ManaExplosionPreview import ManaExplosionPreview
from SkybreakerPreview import SkybreakerPreview
from VacuumImpulseDomePreview import VacuumImpulseDomePreview
from VacuumImpulsePreview import VacuumImpulsePreview
from WaterPowerPreview import CREST as WATER_CREST, FINISH as WATER_FINISH, WaterPowerPreview
from WindShacklesPreview import WindShacklesPreview
from WindSlasherPreview import CAST as WIND_CAST, WIND_TEXTURE, WindSlasherPreview


MAP = "/Game/Combat/Previews/L_DruidEffectReview"
STATION_TAG = "CelestDruidEffectStation"
COLUMNS = 5
STEP_X = 590
STEP_Y = 410
SHARED_PREVIEWS = {29, 30, 36}


def active_skills():
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    return sorted(
        (skill for skill in catalog if skill["type"] != "passive"
         and skill["nr"] not in STANDARD_COMPANION_SKILLS
         and {"Druide", "Alchemist"}.intersection(skill["charClass"])),
        key=lambda skill: (skill["nr"] not in SHARED_PREVIEWS, skill["type"] in {"buff", "selfBuff"}, skill["nr"]),
    )


def spawn(actors, actor_class, label, origin):
    actor = actors.spawn_actor_from_class(actor_class, origin)
    actor.set_actor_label(label)
    return actor


def box(actors, mesh, label, origin, scale):
    actor = spawn(actors, u.StaticMeshActor, label, origin)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_scale3d(scale)
    return actor


def label(actors, material, name, text, origin, facing, size, color):
    actor = spawn(actors, u.TextRenderActor, name, origin)
    actor.set_actor_rotation(facing, False)
    actor.text_render.set_text(text)
    actor.text_render.set_text_material(material)
    actor.text_render.set_world_size(size)
    actor.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    actor.text_render.set_text_render_color(u.Color(r=color[0], g=color[1], b=color[2], a=255))
    return actor


def build(actors, skills, camera, *, station_tag=STATION_TAG, folder_name="Druiden-Skills", captions=None):
    cube = u.load_asset("/Engine/BasicShapes/Cube")
    text = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent")
    rows = (len(skills) + COLUMNS - 1) // COLUMNS
    facing = u.MathLibrary.find_look_at_rotation(u.Vector(0, (rows - 1) * STEP_Y / 2, 40), camera)
    box(actors, cube, "Galerieboden", u.Vector(0, (rows - 1) * STEP_Y / 2, -32),
        u.Vector(COLUMNS * STEP_X / 100 + 2, rows * STEP_Y / 100 + 3, .5))
    for name, rotation, intensity in (("Hauptlicht", u.Rotator(pitch=-58, yaw=-25), 2.2),
                                      ("Fülllicht", u.Rotator(pitch=-38, yaw=130), .75)):
        light = spawn(actors, u.DirectionalLight, name, u.Vector(0, 0, 500))
        light.set_actor_rotation(rotation, False)
        light.light_component.set_editor_property("intensity", intensity)
        light.light_component.set_editor_property("forward_shading_priority", int(name == "Hauptlicht"))
        light.light_component.set_editor_property("cast_shadows", name == "Hauptlicht")

    for index, skill in enumerate(skills):
        number = skill["nr"]
        row, column = divmod(index, COLUMNS)
        origin = u.Vector(((COLUMNS - 1) / 2 - column) * STEP_X, row * STEP_Y, 0)
        folder = f"{folder_name}/{number:03d} {skill['skillName_de']}"
        station = spawn(actors, u.TargetPoint, f"{number:03d} {skill['skillName_de']}", origin)
        station.set_editor_property("tags", [station_tag, str(number)])
        station.set_folder_path(folder)
        pad = box(actors, cube, "Effektfläche", origin + u.Vector(0, 0, -4), u.Vector(5.45, 3.65, .08))
        pad.set_folder_path(folder)
        name = skill["skillName_de"]
        size = min(46, 900 / len(name)) if captions else 46
        title = label(actors, text, "Skillname", name, origin + u.Vector(0, -166, 62),
                      facing, size, (247, 250, 255))
        title.set_folder_path(folder)
        if captions is not None:
            status, color = captions[number]
        elif number in SHARED_PREVIEWS:
            status, color = "Gemeinsame Vorschau", (140, 228, 246)
        else:
            status, color = "Sichtung offen", (255, 215, 151)
        caption = label(actors, text, "Skillnummer und Stand", f"{number:03d}  ·  {status}",
                        origin + u.Vector(0, -187, 34), facing, 29, color)
        caption.set_folder_path(folder)


class TransientActors:
    def __init__(self, actors):
        self.actors = actors
        self.spawned = []

    def spawn_actor_from_class(self, actor_class, origin, rotation=None):
        actor = self.actors.spawn_actor_from_class(actor_class, origin, rotation if rotation is not None else u.Rotator(), True)
        self.spawned.append(actor)
        actor.set_folder_path("Vorschau im Editor")
        return actor


def open_review(focus_wind=False, slow_wind=False, focus_water=False, slow_water=False, focus_skybreaker=False,
                focus_ether_rain=False, focus_vacuum=False, capture=False, vacuum_dome=False, vacuum_classic=False,
                focus_mana_explosion=False, focus_elements=False, focus_shackles=False):
    focus_water = focus_water or slow_water
    focus = next((number for enabled, number in ((focus_shackles, 125), (focus_elements, 194), (focus_mana_explosion, 219),
                 (focus_vacuum or vacuum_dome or vacuum_classic, 118), (focus_ether_rain, 9),
                 (focus_skybreaker, 212), (focus_water, 193), (focus_wind or slow_wind, 221)) if enabled), None)
    playback_rate = .5 if slow_wind or slow_water else 1.
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    if editor.get_game_world():
        raise RuntimeError("Stop Play in Editor before opening the Druid gallery.")
    if hasattr(u, "_celest_druid_review_tick"):
        u.unregister_slate_post_tick_callback(u._celest_druid_review_tick)
        del u._celest_druid_review_tick
        for actor in u._celest_druid_review_actors:
            if u.SystemLibrary.is_valid(actor):
                assert actors.destroy_actor(actor)
        del u._celest_druid_review_actors

    skills = active_skills()
    camera = u.Vector(0, -1400, 2250)
    rotation = u.MathLibrary.find_look_at_rotation(camera, u.Vector(0, 395, 40))
    if u.EditorAssetLibrary.does_asset_exist(MAP):
        if editor.get_editor_world().get_name() != MAP.rsplit("/", 1)[1]:
            assert levels.load_level(MAP)
    else:
        assert levels.new_level(MAP)
        build(actors, skills, camera)
        editor.set_level_viewport_camera_info(camera, rotation)
        assert levels.save_current_level()

    world = editor.get_editor_world()
    stations = {}
    for actor in actors.get_all_level_actors():
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if STATION_TAG in tags:
            number = int(tags[1])
            assert number not in stations, f"Duplicate station for skill {number}"
            stations[number] = actor.get_actor_location()
    assert stations.keys() == {skill["nr"] for skill in skills}, "Station list differs from the catalog"

    if focus is not None:
        center = stations[focus] + u.Vector(0, 20, 100)
        camera = center + u.Vector(110 if focus_water else 28, -715, 220)
        if focus == 212:
            center = stations[focus] + u.Vector(55, 0, 190)
            camera = center + u.Vector(95, -770, 205)
        elif focus == 9:
            center = stations[focus] + u.Vector(0, 10, 125)
            camera = center + u.Vector(56, -930, 390)
        elif focus == 118:
            center = stations[focus] + u.Vector(0, 0, 12)
            camera = center + u.Vector(-125, -420, 480)
        elif focus == 125:
            center = stations[focus] + u.Vector(-30, -24, 125)
            camera = center + u.Vector(-25, -725, 293)
        elif focus == 219:
            center = stations[focus] + u.Vector(0, 0, 97)
            camera = center + u.Vector(-245, 535, 206)
        elif focus == 194:
            center = stations[focus] + u.Vector(0, 0, 92)
            camera = center + u.Vector(-225, -430, 68)
        rotation = u.MathLibrary.find_look_at_rotation(camera, center)
    editor.set_level_viewport_camera_info(camera, rotation)
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(57 if focus is not None else 67, viewport)
    actors.clear_actor_selection_set()
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)

    preview_actors = TransientActors(actors)
    lance_class = u.load_class(None, "/Script/CelestFrontendApi.CelestIceLanceV2Visual")
    lance = preview_actors.spawn_actor_from_class(lance_class, stations[29])
    lance.set_actor_label("Eislanze – Bodenfrost und Ausbruch")
    lance_cast = next(skill["castTimeSeconds"] for skill in skills if skill["nr"] == 29)

    def update_lance(age):
        if age < lance_cast:
            lance.preview_cast(age / lance_cast)
        else:
            lance.preview_eruption(age - lance_cast)

    vines = IceVinesPreview(preview_actors, stations[30])
    energy = EnergyStrikePreview(preview_actors, stations[36])
    previews = [(update_lance, lance_cast + 4., lance_cast + 1.6), (vines.update, VINES_FINISH, .8),
                (energy.update, ENERGY_FINISH, .43)]
    water = WaterPowerPreview(preview_actors, stations[193])
    previews.append((water.update, WATER_FINISH, .87))
    preview_numbers = set(SHARED_PREVIEWS)
    preview_numbers.add(193)
    if focus != 9:
        skybreaker_skill = next(skill for skill in skills if skill["nr"] == 212)
        skybreaker = SkybreakerPreview(preview_actors, stations[212], skybreaker_skill["castTimeSeconds"],
                                     skybreaker_skill["attackExecution"]["hitSequence"][1]["offsetSeconds"])
        previews.append((skybreaker.update, skybreaker.finish, skybreaker.first_hit + .1))
    preview_numbers.add(212)
    rain_skill = next(skill for skill in skills if skill["nr"] == 9)
    rain = EtherRainPreview(preview_actors, editor, stations[9], rain_skill, 1. if focus == 9 else .60)
    previews.append((rain.update, rain.finish, rain.first_hit + .16))
    preview_numbers.add(9)
    vacuum_skill = next(skill for skill in skills if skill["nr"] == 118)
    vacuum_preview = VacuumImpulsePreview if vacuum_classic else VacuumImpulseDomePreview
    vacuum = vacuum_preview(preview_actors, editor, stations[118], vacuum_skill, display_scale=.40)
    previews.append((vacuum.update, vacuum.finish, vacuum.cast + 1.7))
    preview_numbers.add(118)
    shackles_skill = next(skill for skill in skills if skill["nr"] == 125)
    shackles_actor_start = len(preview_actors.spawned)
    shackles = WindShacklesPreview(preview_actors, stations[125], shackles_skill)
    shackles_actor_end = len(preview_actors.spawned)
    if shackles.targets:
        previews.append((shackles.update, shackles.finish, shackles.cast + shackles.APPROACH + 1.18))
        preview_numbers.add(125)
    mana_skill = next(skill for skill in skills if skill["nr"] == 219)
    mana_explosion = ManaExplosionPreview(preview_actors, editor, stations[219], mana_skill)
    mana_sample = mana_explosion.finish if focus == 194 else mana_explosion.cast + .16
    previews.append((mana_explosion.update, mana_explosion.finish, mana_sample))
    preview_numbers.add(219)
    elements_skill = next(skill for skill in skills if skill["nr"] == 194)
    elements = LordOfElementsPreview(preview_actors, stations[194], elements_skill)
    previews.append((elements.update, elements.finish, elements.cast + .70 * elements.FLOW_SECONDS))
    preview_numbers.add(194)
    texture = u.load_asset(WIND_TEXTURE) if u.EditorAssetLibrary.does_asset_exist(WIND_TEXTURE) else None
    if texture:
        wind = WindSlasherPreview(preview_actors, stations[221], editor, texture)
        previews.append((wind.update, wind.finish, WIND_CAST + wind.flight_seconds * .5))
        preview_numbers.add(221)
    elif focus == 221:
        raise RuntimeError(f"Missing wind texture for the review: {WIND_TEXTURE}")

    if focus == 125:
        for actor in preview_actors.spawned[:shackles_actor_start] + preview_actors.spawned[shackles_actor_end:]:
            actor.set_is_temporarily_hidden_in_editor(True)
        previews = [(shackles.update, shackles.finish, shackles.cast + shackles.APPROACH + 1.18)]

    report = ROOT / "tmp/druid-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({"map": MAP, "stations": [
        {"number": skill["nr"], "name": skill["skillName_de"], "type": skill["type"],
         "position": stations[skill["nr"]].to_tuple(), "preview": skill["nr"] in preview_numbers}
        for skill in skills]}, ensure_ascii=False, indent=2), encoding="utf-8")

    started = time.monotonic()
    capture = capture or "-CelestCaptureDruidReview" in u.SystemLibrary.get_command_line()
    shots = [("overview", None)]
    focus_update = None
    if focus == 125:
        focus_update = shackles.update
        shots = [("windfesseln-boee", shackles.cast + .17)]
        shots.extend((f"windfesseln-{name}", shackles.cast + shackles.APPROACH + elapsed)
                     for name, elapsed in (("bodenwind", .21), ("zusammenziehen", .49),
                                           ("halten", 1.13), ("absinken", 2.09)))
    elif focus == 194:
        focus_update = elements.update
        shots = [(f"herr-der-elemente-{name}", elements.cast + phase * elements.FLOW_SECONDS)
                 for name, phase in (("wind", .14), ("erde", .42), ("wasser", .66),
                                     ("wasserspritzer", .895), ("feuer", .99), ("ausklang", 1.15))]
    elif focus == 219:
        focus_update = mana_explosion.update
        shots = [("manaexplosion-manaverlust", mana_explosion.cast * .63),
                 ("manaexplosion-sammlung", mana_explosion.cast - .04),
                 ("manaexplosion-ausbruch", mana_explosion.cast + .11),
                 ("manaexplosion-saturnringe", mana_explosion.cast + .24)]
    elif focus == 118 and not vacuum_classic:
        focus_update = vacuum.update
        shots = [("vakuumimpuls-variante-2-sog", vacuum.cast + 1.15),
                 ("vakuumimpuls-variante-2-kompression", vacuum.field_end - 1.8),
                 ("vakuumimpuls-variante-2-impuls", vacuum.field_end + .16),
                 ("vakuumimpuls-variante-2-druckkuppel", vacuum.field_end + .30)]
    elif focus == 118:
        focus_update = vacuum.update
        pressure_start = vacuum.cast + vacuum.pressure_beats[1][0]
        shots = [("vakuumimpuls-kugel-beginn", vacuum.cast + .62),
                 ("vakuumimpuls-winddruck", pressure_start + vacuum.PRESSURE_DELAY - .02),
                 ("vakuumimpuls-kern-reaktion", pressure_start + vacuum.PRESSURE_DELAY + .25),
                 ("vakuumimpuls-kugel-verdichtet", vacuum.field_end - 1.8),
                 ("vakuumimpuls-vor-aufleuchten", vacuum.field_end - .33),
                 ("vakuumimpuls-kritischer-punkt", vacuum.field_end - .04),
                 ("vakuumimpuls-schockwelle", vacuum.field_end + .18),
                 ("vakuumimpuls-schockwelle-ausklang", vacuum.field_end + .43)]
    elif focus == 9:
        focus_update = rain.update
        shots = [("aetherregen-regelregen", rain.cast + .9),
                 ("aetherregen-vorwarnung", rain.first_hit - .06),
                 ("aetherregen-schaden", rain.first_hit + .04),
                 ("aetherregen-heilung", rain.first_hit + .44)]
    elif focus == 212:
        focus_update = skybreaker.update
        shots = [("himmelsbrecher-cast", skybreaker.first_hit * .82),
                 ("himmelsbrecher-erster-einschlag", skybreaker.first_hit + .08),
                 ("himmelsbrecher-zweiter-einschlag", skybreaker.second_hit + .18)]
    elif focus == 193:
        focus_update = water.update
        shots = [("macht-des-wassers-fluessig-fussring", .38), ("macht-des-wassers-fluessig-aufstieg", .77),
                 ("macht-des-wassers-fluessig-tropfen", 1.02), ("macht-des-wassers-fluessig-spitze", WATER_CREST)]
    elif focus == 221:
        focus_update = wind.update
        shots = [("windschlitzer-bodenkreis", WIND_CAST * .31),
                 ("windschlitzer-knie", WIND_CAST * .49),
                 ("windschlitzer-sammeln", WIND_CAST * .93),
                 ("windschlitzer-flug", WIND_CAST + wind.flight_seconds * .55),
                 ("windschlitzer-kontakt", wind.hit + .026), ("windschlitzer-ausklang", wind.hit + .21)]
    waiting_for_frame = False
    next_shot = 4.
    hold_until = 0.
    next_frame = 0.

    def tick(_delta):
        nonlocal hold_until, next_frame, next_shot, waiting_for_frame
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(u._celest_druid_review_tick)
            del u._celest_druid_review_tick
            del u._celest_druid_review_actors
            return
        elapsed = time.monotonic() - started
        if elapsed < next_frame:
            if focus == 118 and elapsed >= hold_until and (not capture or not shots):
                vacuum.update((elapsed * playback_rate) % (vacuum.finish + 1.))
            return
        next_frame = elapsed + 1 / 30
        if capture and shots and elapsed >= next_shot:
            name, age = shots[0]
            if not waiting_for_frame:
                for update, _, sample in previews:
                    update(sample)
                if age is not None:
                    focus_update(age)
                waiting_for_frame = True
                next_shot = elapsed + .25
            else:
                shots.pop(0)
                waiting_for_frame = False
                next_shot = elapsed + 1.5
                hold_until = elapsed + .4
                u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(report / f"{name}.png"))
            return
        if waiting_for_frame or elapsed < hold_until:
            return
        for update, duration, _ in previews:
            update((elapsed * playback_rate) % (duration + 1.))

    u._celest_druid_review_actors = preview_actors.spawned
    u._celest_druid_review_tick = u.register_slate_post_tick_callback(tick)
    u.log(f"Druid effect review ready: {len(stations)} saved stations and {len(previews)} running previews "
          f"at {playback_rate:g}x playback speed.")


if __name__ == "__main__":
    open_review(focus_wind="--focus-wind" in sys.argv, slow_wind="--slow-wind" in sys.argv,
                focus_water="--focus-water" in sys.argv, slow_water="--slow-water" in sys.argv,
                focus_skybreaker="--focus-skybreaker" in sys.argv, focus_ether_rain="--focus-ether-rain" in sys.argv,
                focus_vacuum="--focus-vacuum" in sys.argv, vacuum_dome="--vacuum-dome" in sys.argv,
                vacuum_classic="--vacuum-classic" in sys.argv,
                focus_mana_explosion="--focus-mana-explosion" in sys.argv,
                focus_elements="--focus-elements" in sys.argv, focus_shackles="--focus-shackles" in sys.argv)
