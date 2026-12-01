"""Open the Herbalist and Witcher skill effect gallery in Unreal Editor."""

import json
import sys
import time
from pathlib import Path

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal"))

from AuraSuppressionPreview import AuraSuppressionPreview
from BallLightningPreview import BallLightningPreview
from ChargedMistPreview import ChargedMistPreview
from ClassEffectReview import STANDARD_COMPANION_SKILLS
from ElectricFieldPreview import ElectricFieldPreview
from OpenDruidEffectReview import COLUMNS, STEP_Y, TransientActors, build
from RagingStormPreview import RagingStormPreview
from TargetedLightningPreview import TargetedLightningPreview
from WindSlasherPreview import WIND_TEXTURE, WindSlasherPreview


MAP = "/Game/Combat/Previews/L_HerbalistEffectReview"
TAG = "CelestHerbalistEffectStation"
MANNEQUIN = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
FROZEN_SURFACE = "/Game/Combat/VFX/HealerSkills/M_FrozenSurface"
SHARED = {29: "Gemeinsame Eislanze", 71: "Standardheilung", 221: "Gemeinsamer Windschlitzer"}
REFERENCES = {46: "Frost am Ziel · Referenz", 165: "Lichtmagier · Referenz"}
GAMEPLAY = {57: "Blitz aus der Hand", 69: "Fliegende Blitzkugel", 112: "Wolke und Blitze"}
DRAFTS = {31: "Bodenentladungen mit Zielkontakt", 56: "Geladener Bodennebel"}


def active_skills():
    lineages = json.loads((ROOT / "data/class-lineages.json").read_text(encoding="utf-8"))
    lineage = next(item for item in lineages if item["key"] == "herbalist")
    aliases = set(lineage["baseAliases"]) | set(lineage["advancedAliases"])
    catalog = json.loads((ROOT / "data/skills.json").read_text(encoding="utf-8"))
    preview_numbers = SHARED.keys() | REFERENCES.keys()
    return sorted(
        (skill for skill in catalog if skill["type"] != "passive"
         and skill["nr"] not in STANDARD_COMPANION_SKILLS and aliases.intersection(skill["charClass"])),
        key=lambda skill: (skill["nr"] not in preview_numbers, skill["nr"]),
    )


def skill_caption(number):
    if number in SHARED:
        return "Gemeinsame Vorschau", (140, 228, 246)
    if number in REFERENCES:
        return REFERENCES[number], (192, 191, 255)
    if number in GAMEPLAY:
        return "VFX im Spiel", (159, 210, 253)
    if number in DRAFTS:
        return "VFX-Entwurf", (159, 210, 253)
    return "Effektentwurf offen", (255, 217, 149)


def preview_target(pool, origin, label):
    figure = pool.spawn_actor_from_class(u.SkeletalMeshActor, origin)
    figure.set_actor_label(label)
    mesh = u.load_asset(MANNEQUIN)
    assert mesh, MANNEQUIN
    figure.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
    return figure


def make_previews(pool, editor, stations, skills, focus, storm_sun, mist_rank):
    if focus in (None, 31):
        field_origin = focus_origin(stations, 31) if focus else stations[31] + u.Vector(0, 24, 0)
        scale = 1. if focus else .70
        placements = [
            (u.Vector(0, 0, 0), "Ziel am Feldzentrum"),
            (u.Vector(112, 78, 0), "Ziel im Feld"),
        ]
        targets = []
        for offset, label in placements:
            target = preview_target(pool, field_origin + offset * scale, f"Elektrisches Feld – {label}")
            target.set_actor_scale3d(u.Vector(scale, scale, scale))
            targets.append(target)
        caster = preview_target(pool, field_origin + u.Vector(-249, 15, 0) * scale, "Elektrisches Feld – Wirker")
        caster.set_actor_scale3d(u.Vector(scale, scale, scale))
        caster.set_actor_rotation(u.Rotator(yaw=-90.), False)
        field = ElectricFieldPreview(pool, field_origin, skills[31], caster, targets, scale)
        sample = field.sample if focus else field.sample - field.ARC_CAPTURE_OFFSET
        field_preview = (field.update, field.finish, sample)
        if focus == 31:
            return {31: field_preview}

    if focus in (None, 56):
        mist_origin = focus_origin(stations, 56) if focus else stations[56] + u.Vector(0, 25, 0)
        scale = 1. if focus else .38
        caster = preview_target(pool, mist_origin + u.Vector(-480, -66, 0) * scale, "Geladener Nebel – Wirker")
        caster.set_actor_rotation(u.Rotator(yaw=-82.), False)
        targets = [
            preview_target(pool, mist_origin, "Geladener Nebel – Anvisiertes Ziel"),
            preview_target(pool, mist_origin + u.Vector(158, -116, 0) * scale, "Geladener Nebel – Gegner im Nebel"),
        ]
        for figure in (caster, *targets):
            figure.set_actor_scale3d(u.Vector(scale, scale, scale))
        mist = ChargedMistPreview(pool, mist_origin, skills[56], caster, targets, scale, mist_rank)
        mist_preview = (mist.update, mist.finish, mist.sample)
        if focus == 56:
            return {56: mist_preview}

    if focus in (None, 57):
        lightning_origin = focus_origin(stations, 57) if focus else stations[57]
        lightning = TargetedLightningPreview(pool, lightning_origin, skills[57], 1. if focus else .58)
        lightning_preview = (lightning.update, lightning.finish, lightning.sample)
        if focus == 57:
            return {57: lightning_preview}

    if focus in (None, 69):
        ball_origin = focus_origin(stations, 69) if focus else stations[69]
        ball = BallLightningPreview(pool, ball_origin, skills[69], 1. if focus else .58)
        ball_preview = (ball.update, ball.finish, ball.sample)
        if focus == 69:
            return {69: ball_preview}

    origin = focus_origin(stations, 112) if focus else stations[112]
    storm = RagingStormPreview(pool, origin, skills[112], 1. if focus else .29, storm_sun)
    storm_preview = (storm.update, storm.finish, storm.sample)
    if focus == 112:
        return {112: storm_preview}

    lance_class = u.load_class(None, "/Script/CelestFrontendApi.CelestIceLanceV2Visual")
    ice = pool.spawn_actor_from_class(lance_class, stations[29])
    ice.set_actor_label("Eislanze – Bodenfrost und Ausbruch")
    lance_cast = skills[29]["castTimeSeconds"]

    def update_lance(age):
        if age < lance_cast:
            ice.preview_cast(age / lance_cast)
        else:
            ice.preview_eruption(age - lance_cast)

    freeze_target = preview_target(pool, stations[46], "Ewiges Eis – Frost am Ziel")
    frozen_material = u.load_asset(FROZEN_SURFACE)
    assert frozen_material, FROZEN_SURFACE
    overlay = u.MaterialLibrary.create_dynamic_material_instance(freeze_target, frozen_material)
    overlay.set_scalar_parameter_value("RestToCentimeters", 1.)
    overlay.set_scalar_parameter_value("BurnStrength", 0.)
    freeze_component = freeze_target.skeletal_mesh_component
    frozen = False

    def update_freeze(age):
        nonlocal frozen
        coverage = max(0., min(1., (age - .25) / .4, (2.75 - age) / .6))
        if coverage > 0.:
            overlay.set_scalar_parameter_value("FreezeCoverage", coverage)
        if frozen != (coverage > 0.):
            frozen = coverage > 0.
            freeze_component.set_overlay_material(overlay if frozen else None)

    heal_target = preview_target(pool, stations[71], "Lebensessenz – Empfänger")
    healing_class = u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual")
    heal = pool.spawn_actor_from_class(healing_class, stations[71])
    heal.start(heal_target, 0)

    def update_heal(age):
        heal.preview_at(age, editor.get_level_viewport_camera_info()[0])

    aura = AuraSuppressionPreview(pool, stations[165], skills[165])
    wind_texture = u.load_asset(WIND_TEXTURE)
    assert wind_texture, WIND_TEXTURE
    wind = WindSlasherPreview(pool, stations[221], editor, wind_texture)

    return {
        29: (update_lance, lance_cast + 4., lance_cast + .28),
        31: field_preview,
        46: (update_freeze, 2.75, .85),
        56: mist_preview,
        57: lightning_preview,
        69: ball_preview,
        71: (update_heal, 1.2, .38),
        112: storm_preview,
        165: (aura.update, aura.finish, aura.sample),
        221: (wind.update, wind.finish, wind.hit - wind.flight_seconds * .5),
    }


def focus_origin(stations, number):
    return u.Vector(0, stations[number].y, stations[number].z)


def open_review(*, capture=False, focus=None, mist_rank=1):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert not editor.get_game_world(), "Bitte den Spielmodus vor dem Kartenwechsel beenden."

    skills = active_skills()
    rows = {skill["nr"]: skill for skill in skills}
    assert focus is None or focus in (GAMEPLAY.keys() | DRAFTS.keys()), focus
    assert 1 <= mist_rank <= rows[56]["maxSkillLv"] and (mist_rank == 1 or focus == 56), mist_rank
    expected_previews = SHARED.keys() | REFERENCES.keys() | GAMEPLAY.keys() | DRAFTS.keys()
    assert expected_previews <= rows.keys(), "Herbalist-Vorschauen mit dem Katalog abgleichen"
    center = u.Vector(0, ((len(skills) - 1) // COLUMNS) * STEP_Y / 2, 38)
    camera = u.Vector(0, -1650, 2340)
    rotation = u.MathLibrary.find_look_at_rotation(camera, center)

    for name in ("_celest_lightmage_review", "_celest_herbalist_review"):
        cleanup = getattr(u, name, None)
        if cleanup:
            cleanup()
    map_name = MAP.rsplit("/", 1)[1]
    if not u.EditorAssetLibrary.does_asset_exist(MAP):
        assert levels.new_level(MAP), MAP
        captions = {number: skill_caption(number) for number in rows}
        build(actors, skills, camera, station_tag=TAG, folder_name="Kräuterkundler-Skills", captions=captions)
        editor.set_level_viewport_camera_info(camera, rotation)
        assert levels.save_current_level(), MAP
        assert levels.load_level(MAP), MAP
    elif editor.get_editor_world().get_name() != map_name:
        assert levels.load_level(MAP), MAP
    world = editor.get_editor_world()

    stations = {}
    for actor in actors.get_all_level_actors():
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if TAG in tags:
            number = int(tags[1])
            assert number not in stations, number
            stations[number] = actor.get_actor_location()
    assert stations.keys() == rows.keys(), "Gespeicherte Stationen passen nicht zum Katalog"
    assert len({origin.to_tuple() for origin in stations.values()}) == len(stations), "Stationen überlappen sich"

    if focus:
        origin = focus_origin(stations, focus)
        if focus == 112:
            center = origin + u.Vector(0, 0, 650)
            camera = origin + u.Vector(510, -3320, 1080)
        elif focus == 31:
            center = origin + u.Vector(-31, 8, 54)
            camera = origin + u.Vector(95, -605, 420)
        elif focus == 56:
            center = origin + u.Vector(-37, 10, 78)
            camera = origin + u.Vector(65, -1050, 510)
        else:
            center = origin + u.Vector(0, 0, 115)
            camera = origin + u.Vector(100, -950, 410)
        rotation = u.MathLibrary.find_look_at_rotation(camera, center)
    editor.set_level_viewport_camera_info(camera, rotation)
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(62 if focus else 66, viewport)
    actors.clear_actor_selection_set()
    for command in ("r.EyeAdaptationQuality 0", "r.MotionBlurQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)

    pool = TransientActors(actors)
    hidden_captions = []
    gallery_light = None

    def clear_actors():
        if gallery_light and u.SystemLibrary.is_valid(gallery_light):
            gallery_light.set_visibility(True, False)
        for caption in hidden_captions:
            if u.SystemLibrary.is_valid(caption):
                caption.set_is_temporarily_hidden_in_editor(False)
        for actor in pool.spawned:
            if u.SystemLibrary.is_valid(actor):
                actors.destroy_actor(actor)

    try:
        storm_sun = None
        if focus == 112:
            key = next(actor for actor in actors.get_all_level_actors()
                       if isinstance(actor, u.DirectionalLight) and actor.get_actor_label() == "Hauptlicht")
            gallery_light = key.light_component
            storm_sun = pool.spawn_actor_from_class(u.DirectionalLight, focus_origin(stations, 112),
                                                     u.Rotator(pitch=-82, yaw=-25))
            storm_sun.set_actor_label("Tobender Sturm – Vorschau-Sonne")
            storm_sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
            storm_sun.light_component.set_intensity(gallery_light.get_editor_property("intensity"))
            storm_sun.light_component.set_editor_property("forward_shading_priority", 2)
            gallery_light.set_visibility(False, False)
        previews = make_previews(pool, editor, stations, rows, focus, storm_sun, mist_rank)
        assert previews.keys() == ({focus} if focus else expected_previews)
        new_captions = {f"{number:03d}  ·  Effektentwurf offen": number
                        for number in GAMEPLAY.keys() | DRAFTS.keys()}
        for actor in actors.get_all_level_actors():
            if not isinstance(actor, u.TextRenderActor):
                continue
            caption = str(actor.text_render.get_editor_property("text"))
            if focus:
                hidden_captions.append(actor)
                actor.set_is_temporarily_hidden_in_editor(True)
            elif caption in new_captions:
                number = new_captions[caption]
                status, color = skill_caption(number)
                replacement = pool.spawn_actor_from_class(
                    u.TextRenderActor, actor.get_actor_location(), actor.get_actor_rotation())
                replacement.text_render.set_text(f"{number:03d}  ·  {status}")
                replacement.text_render.set_world_size(29)
                replacement.text_render.set_text_material(actor.text_render.get_material(0))
                replacement.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
                replacement.text_render.set_text_render_color(u.Color(*color, 255))
                hidden_captions.append(actor)
                actor.set_is_temporarily_hidden_in_editor(True)
    except Exception:
        clear_actors()
        raise

    report = ROOT / "tmp/herbalist-effect-review"
    report.mkdir(parents=True, exist_ok=True)
    (report / "stations.json").write_text(json.dumps({
        "map": MAP,
        "stations": [{"number": number, "name": skill["skillName_de"], "position": stations[number].to_tuple(),
                      "previewSource": SHARED.get(number) or REFERENCES.get(number)
                      or GAMEPLAY.get(number) or DRAFTS.get(number),
                      "gameplayVfx": number in GAMEPLAY}
                     for number, skill in rows.items()],
    }, ensure_ascii=False, indent=2), encoding="utf-8")
    started = time.monotonic()
    next_frame = 0.
    captures = {31: (
        ("elektrisches-feld-cast.png", 2.17),
        ("elektrisches-feld-puls.png", 0.),
        ("elektrisches-feld-anlauf.png", .062),
        ("elektrisches-feld-kriechen.png", ElectricFieldPreview.ARC_CAPTURE_OFFSET),
    ), 56: (
        ("geladener-nebel-vor-impuls.png", .65),
        ("geladener-nebel-entladung.png", 0.),
        ("geladener-nebel-stand.png", -.76),
        ("geladener-nebel-wandernde-blitze.png", -.87),
    ), 112: (
        ("tobender-sturm-boden-vorher.png", 1.845),
        ("tobender-sturm-aufbau.png", 1.15),
        ("tobender-sturm-wolke.png", .29),
        ("tobender-sturm-blitzabstieg.png", .13),
        ("tobender-sturm-blitze.png", 0.),
    ), 57: (
        ("gezielter-blitz-ladung.png", .13),
        ("gezielter-blitz-flug.png", .054),
        ("gezielter-blitz-treffer.png", 0.),
    ), 69: (
        ("kugelblitz-ladung-klein.png", .35),
        ("kugelblitz-ladung.png", .28),
        ("kugelblitz-ladung-gross.png", .205),
        ("kugelblitz-flug.png", 0.),
        ("kugelblitz-treffer.png", -.195),
    )}.get(focus, (("overview.png", 0.),))
    capture_index = 0

    def cleanup():
        u.unregister_slate_post_tick_callback(handle)
        if editor.get_editor_world() == world:
            clear_actors()
        del u._celest_herbalist_review

    def tick(_delta):
        nonlocal next_frame, capture_index
        if editor.get_editor_world() != world:
            cleanup()
            return
        elapsed = time.monotonic() - started
        if elapsed < next_frame:
            return
        next_frame = elapsed + 1. / (60. if focus else 30.)
        hold_pose = capture and capture_index < len(captures)
        hold_offset = captures[capture_index][1] if hold_pose else None
        for update, duration, sample in previews.values():
            update((sample - (hold_offset or 0.)) if hold_pose else elapsed % (duration + 1.))
        if hold_pose and elapsed >= 2. + capture_index * 1.5:
            filename = captures[capture_index][0]
            u.AutomationLibrary.take_high_res_screenshot(1600, 1000, str(report / filename))
            capture_index += 1

    handle = u.register_slate_post_tick_callback(tick)
    u._celest_herbalist_review = cleanup
    u.log(f"HERBALIST_GALLERY_READY stations={len(stations)} loops={len(previews)}")


if __name__ == "__main__":
    capture = "--capture" in sys.argv or "-CelestCaptureHerbalistReview" in u.SystemLibrary.get_command_line()
    focus = next((int(arg.split("=", 1)[1]) for arg in sys.argv if arg.startswith("--focus=")), None)
    mist_rank = next((int(arg.split("=", 1)[1]) for arg in sys.argv if arg.startswith("--mist-rank=")), 1)
    open_review(capture=capture, focus=focus, mist_rank=mist_rank)
