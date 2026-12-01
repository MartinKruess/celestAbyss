"""Build or open the saved Lightmage effect gallery in Unreal Editor."""

import json
import sys
import time
from pathlib import Path

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))

from ClassEffectReview import STANDARD_COMPANION_SKILLS
from AuraSuppressionPreview import AuraSuppressionPreview
from AuroraWavesPreview import AuroraWavesPreview
from DivineNovaPreview import DivineNovaPreview
from EnergyStrikePreview import EnergyStrikePreview, FINISH as ENERGY_FINISH, HIT as ENERGY_HIT
from FaithWingsPreview import FaithWingsPreview
from HeavenJudgementPreview import HeavenJudgementPreview
from HolyCrossPreview import HolyCrossPreview
from HolyDestructionPreview import HolyDestructionPreview
from LightSwordPreview import LightSwordPreview, FINISH as SWORD_FINISH, HIT as SWORD_HIT
from LuminosPreview import LuminosPreview
from OpenDruidEffectReview import COLUMNS, STEP_Y, TransientActors, build
from PunishingLightPreview import PunishingLightPreview
from SanctifiedBarrierPreview import SanctifiedBarrierPreview
from SkybreakerPreview import SkybreakerPreview


MAP = "/Game/Combat/Previews/L_LightmageEffectReview"
TAG = "CelestLightmageEffectStation"
SHARED = {212: "Druide", 29: "Druide und Heiler", 36: "Druide und Heiler",
          41: "Standardheilung", 101: "Heiler"}
GAMEPLAY = {8, 74, 117, 165, 211, 213, 215, 216, 217, 218, 228, 231}
REVIEWED_WARDS = {165, 228}
DRAFTS = {74, 117, 211, 213, 215, 216, 217, 231}


def active_skills():
    data = ROOT / "data"
    lineages = json.loads((data / "class-lineages.json").read_text(encoding="utf-8"))
    lineage = next(item for item in lineages if item["key"] == "luminet")
    names = set(lineage["baseAliases"]) | set(lineage["advancedAliases"])
    catalog = json.loads((data / "skills.json").read_text(encoding="utf-8"))
    skills = [row for row in catalog if row["type"] != "passive" and row["nr"] not in STANDARD_COMPANION_SKILLS
              and names.intersection(row["charClass"])]
    assert {row["nr"] for row in skills} == SHARED.keys() | GAMEPLAY, "Lichtmagier-Galeriebestand abgleichen"
    return sorted(skills, key=lambda row: (0 if row["nr"] in SHARED else 2 if row["nr"] == 228 else 1,
                                          9 if row["nr"] == 212 else row["nr"]))


def prepare_map(editor, actors, levels, skills):
    center = u.Vector(0, ((len(skills) - 1) // COLUMNS) * STEP_Y / 2, 38)
    camera = u.Vector(0, -1650, 2340)
    if not u.EditorAssetLibrary.does_asset_exist(MAP):
        assert levels.new_level(MAP), MAP
        captions = {number: (f"Vorhanden: {source}", (140, 228, 246)) for number, source in SHARED.items()}
        captions.update({number: ("Im Spiel · Optik offen", (255, 217, 149)) for number in GAMEPLAY})
        captions.update({number: ("VFX im Spiel", (140, 228, 246)) for number in REVIEWED_WARDS})
        build(actors, skills, camera, station_tag=TAG, folder_name="Lichtmagier-Skills", captions=captions)
        editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
        assert levels.save_current_level(), MAP
    elif editor.get_editor_world().get_name() != MAP.rsplit("/", 1)[1]:
        assert levels.load_level(MAP), MAP

    stations = {}
    swapped = False
    for actor in actors.get_all_level_actors():
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if TAG in tags:
            number = int(tags[1])
            if number == 9:
                old_folder = str(actor.get_folder_path())
                for part in actors.get_all_level_actors():
                    if str(part.get_folder_path()) != old_folder:
                        continue
                    part.set_folder_path("Lichtmagier-Skills/212 Himmelsbrecher")
                    if isinstance(part, u.TextRenderActor):
                        text = part.text_render
                        previous = str(text.get_editor_property("text"))
                        text.set_text(previous.replace("009", "212") if previous.startswith("009") else "Himmelsbrecher")
                number = 212
                actor.set_actor_label("212 Himmelsbrecher")
                actor.set_editor_property("tags", [TAG, "212"])
                swapped = True
            assert number not in stations, number
            stations[number] = actor.get_actor_location()
    assert stations.keys() == {row["nr"] for row in skills}, "Gespeicherte Stationen passen nicht zum Katalog"
    if swapped:
        assert levels.save_current_level(), MAP
    return stations, camera, center


def make_previews(actors, editor, stations, skills, focus):
    previews = {}
    if focus in (None, 212):
        skill = skills[212]
        sky = SkybreakerPreview(actors, stations[212], skill["castTimeSeconds"],
                                skill["attackExecution"]["hitSequence"][1]["offsetSeconds"])
        previews[212] = (sky.update, sky.finish, sky.first_hit + .10)
    if focus in (None, 29):
        lance_class = u.load_class(None, "/Script/CelestFrontendApi.CelestIceLanceV2Visual")
        ice = actors.spawn_actor_from_class(lance_class, stations[29])
        ice.set_actor_label("Eislanze – Bodenfrost und Ausbruch")
        cast = skills[29]["castTimeSeconds"]

        def update_lance(age):
            if age < cast:
                ice.preview_cast(age / cast)
            else:
                ice.preview_eruption(age - cast)

        previews[29] = (update_lance, cast + 4., cast + .28)
    if focus in (None, 36):
        energy = EnergyStrikePreview(actors, stations[36])
        previews[36] = (energy.update, ENERGY_FINISH, ENERGY_HIT + .05)
    if focus in (None, 41):
        origin = stations[41]
        mesh = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin)
        figure.set_actor_label("Erste Hilfe – Empfänger")
        figure.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
        visual = actors.spawn_actor_from_class(u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual"), origin)
        visual.start(figure, 0)

        def update_heal(age):
            visual.preview_at(age, editor.get_level_viewport_camera_info()[0])

        previews[41] = (update_heal, 1.2, .38)
    if focus in (None, 74):
        faith = FaithWingsPreview(actors, stations[74], skills[74])
        previews[74] = (faith.update, faith.finish, faith.sample)
    if focus in (None, 101):
        sword = LightSwordPreview(actors, stations[101], 1. if focus else .24)
        previews[101] = (sword.update, SWORD_FINISH, SWORD_HIT + .04)
    if focus in (None, 117):
        judgement = HeavenJudgementPreview(actors, editor, stations[117], skills[117])
        previews[117] = (judgement.update, judgement.finish, judgement.second_hit + .17)
    if focus in (None, 165):
        aura = AuraSuppressionPreview(actors, stations[165], skills[165])
        previews[165] = (aura.update, aura.finish, aura.sample)
    if focus in (None, 211):
        aurora = AuroraWavesPreview(actors, stations[211], skills[211], 1. if focus else .88)
        previews[211] = (aurora.update, aurora.finish, aurora.sample)
    if focus in (None, 213):
        punishing = PunishingLightPreview(actors, editor, stations[213], skills[213])
        previews[213] = (punishing.update, punishing.finish, punishing.light_peak)
    if focus in (None, 215):
        cross = HolyCrossPreview(actors, stations[215], skills[215])
        previews[215] = (cross.update, cross.finish, cross.cast + .18)
    if focus in (None, 216):
        destruction = HolyDestructionPreview(actors, editor, stations[216], skills[216])
        previews[216] = (destruction.update, destruction.finish, destruction.cast * .95)
    if focus in (None, 217):
        nova = DivineNovaPreview(actors, stations[217], skills[217], 1. if focus else .72)
        previews[217] = (nova.update, nova.finish, nova.hit + .14)
    if focus in (None, 228):
        barrier = SanctifiedBarrierPreview(actors, stations[228], skills[228], scale=.46 if focus is None else 1.)
        previews[228] = (barrier.update, barrier.finish, barrier.sample)
    if focus in (None, 231):
        luminos = LuminosPreview(actors, stations[231], skills[231])
        # Slow only the gallery playback so the wing poses are easy to inspect.
        rate = .55
        previews[231] = (lambda age: luminos.update(age * rate), luminos.finish / rate, luminos.sample / rate)
    return previews


def open_review(focus=None, *, build_only=False, capture=False):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world(), "Bitte den Spielmodus vor dem Kartenwechsel beenden."
    skills = active_skills()
    rows = {row["nr"]: row for row in skills}
    assert focus is None or focus in rows, focus

    previous = getattr(u, "_celest_lightmage_review", None)
    if previous:
        previous()
    stations, camera, center = prepare_map(editor, actors, levels, skills)
    world = editor.get_editor_world()
    # Interrupted previews can leave transient actors outside the editor subsystem's actor list.
    for actor in u.GameplayStatics.get_all_actors_of_class(world, u.Actor):
        if str(actor.get_folder_path()) == "Vorschau im Editor" or actor.get_actor_label().startswith("Ätherregen – "):
            assert actors.destroy_actor(actor)
    report = ROOT / "tmp/lightmage-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({"map": MAP, "stations": [
        {"number": n, "name": rows[n]["skillName_de"], "position": at.to_tuple(),
         "previewSource": ("Spieloptik" if n in REVIEWED_WARDS else
                           "Erster VFX-Entwurf" if n in DRAFTS else SHARED.get(n)),
         "runtime": n in GAMEPLAY or n in SHARED} for n, at in stations.items()]}, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log(f"LIGHTMAGE_GALLERY_READY stations={len(stations)} reusable={len(SHARED)}")
    if build_only:
        return

    pool = TransientActors(actors)
    hidden_captions = []
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, u.TextRenderActor):
            continue
        text = str(actor.text_render.get_editor_property("text"))
        if focus in (117, 165, 211, 213, 216, 228, 231) or (focus == 74 and not str(actor.get_folder_path()).startswith("Lichtmagier-Skills/074 ")):
            hidden_captions.append(actor)
            actor.set_is_temporarily_hidden_in_editor(True)
            continue
        prefix = text[:3]
        if not prefix.isdecimal():
            continue
        number = int(prefix)
        if number not in DRAFTS | REVIEWED_WARDS or not text.startswith(prefix + " "):
            continue
        caption = pool.spawn_actor_from_class(u.TextRenderActor, actor.get_actor_location(), actor.get_actor_rotation())
        status = "VFX im Spiel" if number in REVIEWED_WARDS else "VFX-Entwurf"
        caption.text_render.set_text(f"{prefix}  ·  {status}")
        caption.text_render.set_world_size(29)
        caption.text_render.set_text_material(actor.text_render.get_material(0))
        caption.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
        caption.text_render.set_text_render_color(u.Color(140, 228, 246, 255))
        actor.set_is_temporarily_hidden_in_editor(True)
        hidden_captions.append(actor)
    if focus is not None:
        origin = stations[focus]
        camera = origin + ({74: u.Vector(153, -585, 210), 101: u.Vector(-165, -2310, 940), 212: u.Vector(95, -770, 395),
                            117: u.Vector(38, -420, 575), 165: u.Vector(-185, -300, 127),
                            211: u.Vector(420, -670, 400),
                            213: u.Vector(-205, -695, 295), 215: u.Vector(-385, -445, 228),
                            216: u.Vector(-365, 410, 254), 228: u.Vector(-510, -970, 455),
                            231: u.Vector(355, -470, 510)}.get(focus, u.Vector(55, -775, 305)))
        center = origin + ({101: u.Vector(-175, 0, 750)}.get(
            focus, u.Vector(0, 0, {74: 126, 117: 95, 165: 92, 212: 190, 213: 205, 216: 132, 228: 155}.get(focus, 85))))
    editor.set_level_viewport_camera_info(camera, u.MathLibrary.find_look_at_rotation(camera, center))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov({None: 66, 165: 65, 228: 69}.get(focus, 62), viewport)
    actors.clear_actor_selection_set()
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)
    previews = make_previews(pool, editor, stations, rows, focus)
    started = time.monotonic()
    next_frame = 0.
    captured_at = None

    def cleanup():
        u.unregister_slate_post_tick_callback(handle)
        if editor.get_editor_world() == world:
            for actor in hidden_captions:
                actor.set_is_temporarily_hidden_in_editor(False)
            for actor in pool.spawned:
                if u.SystemLibrary.is_valid(actor):
                    actors.destroy_actor(actor)
        del u._celest_lightmage_review

    def tick(_delta):
        nonlocal next_frame, captured_at
        if editor.get_editor_world() != world:
            cleanup()
            return
        elapsed = time.monotonic() - started
        if elapsed < next_frame:
            return
        next_frame = elapsed + 1. / (60. if focus in (117, 165, 211, 213, 216, 228, 231) else 30.)
        hold_pose = capture and (captured_at is None or elapsed < captured_at + .5)
        for update, duration, sample in previews.values():
            update(sample if hold_pose else elapsed % (duration + 1.))
        if capture and captured_at is None and elapsed >= 2.:
            captured_at = elapsed
            filename = {74: "faith-wings.png", 117: "heaven-judgement.png", 165: "aura-suppression.png",
                        211: "aurora-waves.png",
                        213: "punishing-light.png", 215: "holy-cross.png",
                        216: "holy-destruction.png", 228: "sanctified-barrier.png",
                        231: "luminos.png"}.get(focus, "overview.png")
            u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(report / filename))

    handle = u.register_slate_post_tick_callback(tick)
    u._celest_lightmage_review = cleanup
    u.log(f"LIGHTMAGE_PREVIEWS_READY loops={len(previews)}")


if __name__ == "__main__":
    command = u.SystemLibrary.get_command_line()
    focus = next((int(arg.split("=", 1)[1]) for arg in sys.argv if arg.startswith("--focus=")), None)
    open_review(focus, build_only="-CelestBuildLightmageReview" in command,
                capture="-CelestCaptureLightmageReview" in command)
