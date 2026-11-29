"""Import the Tripo 451 dragon and its playable material review in FrontendApiHost."""

from pathlib import Path
import shutil
import zipfile

import unreal as u


ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / 'unreal/FrontendApiHost'
SOURCE = Path.home() / 'Downloads/tripo_texture_451de50d-3096-4a35-a96b-0bd13c637857.zip'
DEST = '/Game/Creatures/WorldBosses/ArmoredDragon'
REVIEW = DEST + '/Lookdev/L_ArmoredDragonReview'

assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
tools = u.AssetToolsHelpers.get_asset_tools()
materials = u.MaterialEditingLibrary


def import_file(file, asset_type, factory, options=None):
    path = f'{DEST}/{file.stem}'
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        task.filename = str(file)
        task.destination_path = DEST
        task.automated = True
        task.factory = factory
        if options is not None:
            task.options = options
        tools.import_asset_tasks([task])
    asset = assets.load_asset(path)
    if not isinstance(asset, asset_type):
        raise RuntimeError(f'Import did not produce {asset_type.__name__} at {path}')
    return asset


def import_source():
    stage = ROOT / 'tmp/armored-dragon-source'
    stage.mkdir(parents=True, exist_ok=True)
    names = {f'{SOURCE.stem}.fbx': 'SM_ArmoredDragon.fbx'}
    roles = ('BaseColor', 'Normal', 'Metallic', 'Roughness')
    prefix = 'armored-fantasy-dragon-3d-model-ihbjcmwlugz_Material_01'
    names.update({f'{prefix}_{role}.png': f'T_ArmoredDragon_{role}.png' for role in roles})
    with zipfile.ZipFile(SOURCE) as archive:
        for original, staged in names.items():
            with archive.open(original) as source, (stage / staged).open('wb') as target:
                shutil.copyfileobj(source, target)

    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    options.import_materials = False
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.auto_generate_collision = False
    options.static_mesh_import_data.generate_lightmap_u_vs = False
    mesh = import_file(stage / 'SM_ArmoredDragon.fbx', u.StaticMesh, u.FbxFactory(), options)

    textures = {}
    for role in roles:
        texture = import_file(stage / f'T_ArmoredDragon_{role}.png', u.Texture2D, u.TextureFactory())
        compression = {
            'BaseColor': u.TextureCompressionSettings.TC_DEFAULT,
            'Normal': u.TextureCompressionSettings.TC_NORMALMAP,
        }.get(role, u.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property('compression_settings', compression)
        texture.set_editor_property('srgb', role == 'BaseColor')
        texture.set_editor_property('flip_green_channel', role == 'Normal')
        assert assets.save_loaded_asset(texture, False), texture.get_path_name()
        textures[role] = texture
    return mesh, textures


def build_material(textures):
    name = 'M_ArmoredDragon'
    path = f'{DEST}/{name}'
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    material = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    material.set_editor_property('two_sided', True)

    def node(cls, x, y, **properties):
        expression = materials.create_material_expression(material, cls, x, y)
        for key, value in properties.items():
            expression.set_editor_property(key, value)
        return expression

    inputs = (
        ('BaseColor', u.MaterialSamplerType.SAMPLERTYPE_COLOR, 'RGB', u.MaterialProperty.MP_BASE_COLOR),
        ('Normal', u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 'RGB', u.MaterialProperty.MP_NORMAL),
        ('Metallic', u.MaterialSamplerType.SAMPLERTYPE_MASKS, 'R', u.MaterialProperty.MP_METALLIC),
        ('Roughness', u.MaterialSamplerType.SAMPLERTYPE_MASKS, 'R', u.MaterialProperty.MP_ROUGHNESS),
    )
    for index, (role, sampler, output, destination) in enumerate(inputs):
        sample = node(u.MaterialExpressionTextureSample, -720, index * 240,
                      texture=textures[role], sampler_type=sampler)
        if role == 'Roughness':
            adjustment = node(u.MaterialExpressionScalarParameter, -720, 960,
                              parameter_name='RoughnessIncrease', default_value=0.0,
                              slider_min=0.0, slider_max=1.0)
            ramp = node(u.MaterialExpressionLinearInterpolate, -310, 720, const_b=1.0)
            assert materials.connect_material_expressions(sample, output, ramp, 'A')
            assert materials.connect_material_expressions(adjustment, '', ramp, 'Alpha')
            sample, output = ramp, ''
        assert materials.connect_material_property(sample, output, destination), role
    materials.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def build_review_material(material):
    name = 'MI_ArmoredDragon_SofterHighlights'
    path = f'{DEST}/{name}'
    instance = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, DEST, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    materials.set_material_instance_parent(instance, material)
    materials.set_material_instance_scalar_parameter_value(instance, 'RoughnessIncrease', 0.16)
    assert abs(materials.get_material_instance_scalar_parameter_value(instance, 'RoughnessIncrease') - 0.16) < 1e-6
    assert assets.save_loaded_asset(instance, False)
    return instance


def build_review(mesh, material):
    eye = u.Vector(560, -880, 250)
    facing = u.Rotator(pitch=-3, yaw=122)
    if assets.does_asset_exist(REVIEW):
        assert levels.load_level(REVIEW)
        review_actors = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
        review_actors['Armored Dragon'].static_mesh_component.set_material(0, material)
        start = review_actors['Dragon Review Start']
        start.set_actor_location(eye, False, False)
        start.set_actor_rotation(facing, False)
        assert levels.save_current_level()
        return
    assert levels.new_level(REVIEW)
    editor.get_editor_world().get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)

    def spawn(cls, label, location, rotation=None):
        actor = actors.spawn_actor_from_class(cls, location, rotation or u.Rotator())
        actor.set_actor_label(label)
        return actor

    bounds = mesh.get_bounds()
    size = bounds.box_extent * 2.0
    # Keep the exported proportions and choose a roughly 11 m span for the review.
    scale = 1116.0 / max(size.x, size.y, size.z)
    dragon = spawn(u.StaticMeshActor, 'Armored Dragon',
                   u.Vector(-bounds.origin.x, -bounds.origin.y, bounds.box_extent.z - bounds.origin.z) * scale)
    component = dragon.static_mesh_component
    assert component.set_static_mesh(mesh)
    component.set_material(0, material)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    dragon.set_actor_scale3d(u.Vector(scale, scale, scale))

    ground = spawn(u.StaticMeshActor, 'Ground', u.Vector(0, 0, -50))
    assert ground.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
    ground.set_actor_scale3d(u.Vector(50, 50, 1))

    sun = spawn(u.DirectionalLight, 'Sun', u.Vector(0, 0, 550), u.Rotator(pitch=-39, yaw=30))
    sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    sun.light_component.set_intensity(5.0)
    spawn(u.SkyAtmosphere, 'Sky', u.Vector())
    sky = spawn(u.SkyLight, 'Sky fill', u.Vector())
    sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property('real_time_capture', True)

    spawn(u.PlayerStart, 'Dragon Review Start', eye, facing)
    editor.set_level_viewport_camera_info(eye, facing)
    assert levels.save_current_level()


def main():
    assert Path(u.Paths.project_dir()).resolve() == HOST.resolve()
    mesh, textures = import_source()
    slots = mesh.get_editor_property('static_materials')
    assert len(slots) == 1, slots
    material = build_material(textures)
    mesh.set_material(0, material)
    assert mesh.get_material(0) == material
    assert assets.save_loaded_asset(mesh, False)
    build_review(mesh, build_review_material(material))
    extent = mesh.get_bounds().box_extent
    sections = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    u.log(f'ARMORED_DRAGON_READY: size cm {(extent * 2.0).to_tuple()}, '
          f'LOD0 vertices {sections.get_number_verts(mesh, 0)}, '
          f'textures {[(role, t.blueprint_get_size_x(), t.blueprint_get_size_y()) for role, t in textures.items()]}')


main()
