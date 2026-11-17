"""Open an isolated greataxe review of the overhead Great Sword Slash (1)."""
from pathlib import Path
import json
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/EarthquakeReview/"
source = "/Game/Combat/Animations/Adventurer/Candidates/A_Great_Sword_Slash_1"
assets = u.EditorAssetLibrary
if not assets.does_asset_exist(source):
    tools=u.AssetToolsHelpers.get_asset_tools()
    previous=json.loads((root/'tmp/crossbow-download-import.json').read_text())
    source=u.load_asset(previous[0]['sourceMesh'])
    target=u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
    retarget=u.load_asset('/Game/WeaponReview20261102/Rigs/RTG_Weapon20261102_Mixamo_Quinn')
    assert source and target and retarget
    registry=u.AssetRegistryHelpers.get_asset_registry()
    for file,name in [('Great Sword Slash (1).fbx','A_Great_Sword_Slash_1')]:
        folder='/Game/AdventurerReview20261106/Source/'+name
        options=u.FbxImportUI()
        for key,value in dict(automated_import_should_detect_type=False,import_as_skeletal=True,
                              import_mesh=False,import_animations=True,import_materials=False,
                              import_textures=False,skeleton=source.get_editor_property('skeleton'),
                              mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION).items():
            options.set_editor_property(key,value)
        options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',False)
        options.anim_sequence_import_data.set_editor_property('custom_sample_rate',60)
        task=u.AssetImportTask()
        task.filename=str(root/'unreal/ArtSource/Animations/Adventurer20261106'/file)
        task.destination_path=folder;task.destination_name=name;task.automated=True
        task.replace_existing=False;task.save=True;task.options=options;task.factory=u.FbxFactory()
        tools.import_asset_tasks([task])
        clips=[a.get_asset() for a in registry.get_assets_by_path(folder,True)
               if isinstance(a.get_asset(),u.AnimSequence)]
        selected=[a for a in clips if 'mixamo_com' in a.get_name().lower()]
        if not selected and len(clips)==1:selected=clips
        assert len(selected)==1,[(a.get_name()) for a in clips]
        inputs=u.IKRetargetBatchOperationInputs()
        for key,value in dict(assets_to_retarget=[registry.get_asset_by_object_path(selected[0].get_path_name())],
                              source_mesh=source,target_mesh=target,ik_retarget_asset=retarget,
                              target_path='/Game/AdventurerReview20261106/Quinn',prefix='RT_',
                              include_referenced_assets=False,overwrite_existing_files=False).items():
            inputs.set_editor_property(key,value)
        results=u.IKRetargetBatchOperation.run_batch_retarget(inputs)
        assert len(results)==1
        clip=tools.duplicate_asset(name,'/Game/Combat/Animations/Adventurer/Candidates',results[0].get_asset())
        assert clip
        assert assets.save_loaded_asset(clip,False)
clip = u.load_asset(source)
body_mesh = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
axe_mesh = u.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
assert clip and body_mesh and axe_mesh

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
sequence_editor = u.LevelSequenceEditorBlueprintLibrary
V, R = u.Vector, u.Rotator
level = folder + "L_Erdbeben_Ueberkopfhieb"
sequence_path = folder + "LS_Erdbeben_Ueberkopfhieb"
if assets.does_asset_exist(level):
    assert levels.load_level(level)
    sequence = u.load_asset(sequence_path)
else:
    assert levels.new_level(level)

    def spawn(cls, label, pos=(0,0,0)):
        actor = actors.spawn_actor_from_class(cls,V(*pos))
        actor.set_actor_label(label)
        return actor

    floor = spawn(u.StaticMeshActor, "Review floor",(0,0,-.25))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
    floor.set_actor_scale3d(V(25,25,1))
    for pitch,yaw,intensity in [(-42,52,4.5),(-55,-135,2.8),(-25,-53,2.)]:
        light = spawn(u.DirectionalLight, "Review light",(0,0,350))
        light.set_actor_rotation(R(pitch=pitch,yaw=yaw),False)
        light.light_component.set_editor_property("intensity",intensity)

    body = spawn(u.SkeletalMeshActor, "Butcher - uncut overhead candidate")
    component = body.skeletal_mesh_component
    component.set_skeletal_mesh_asset(body_mesh)
    component.set_editor_property("disable_post_process_blueprint",True)
    component.override_animation_data(clip,False,False,0.,1.)
    axe = spawn(u.StaticMeshActor, "Crystal greataxe - provisional fight grip")
    axe.static_mesh_component.set_static_mesh(axe_mesh)
    axe.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    axe.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    dock = json.loads((root/"unreal/ArtSource/Weapons/CrystalGreataxe/stances.json").read_text())["states"][-1]
    axe.attach_to_component(component, "hand_r", u.AttachmentRule.KEEP_RELATIVE,
                            u.AttachmentRule.KEEP_RELATIVE,u.AttachmentRule.KEEP_RELATIVE,False)
    axe.static_mesh_component.set_editor_property("relative_location", V(*dock["position"]))
    axe.static_mesh_component.set_editor_property("relative_rotation", R(*dock["rotation"]))
    tools = u.AssetToolsHelpers.get_asset_tools()
    sequence = tools.create_asset("LS_Erdbeben_Ueberkopfhieb",folder.rstrip("/"),u.LevelSequence,u.LevelSequenceFactoryNew())
    sequence.set_display_rate(u.FrameRate(60,1))
    count = u.AnimationLibrary.get_num_frames(clip)
    sequence.set_playback_start(0)
    sequence.set_playback_end(count+1)
    section = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
    params = section.get_editor_property("params")
    params.set_editor_property("animation",clip)
    section.set_editor_property("params",params)
    section.set_range(0,count+1)

    eye, focus = V(340,275,158), V(0,51,108)
    editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
    assert assets.save_loaded_asset(sequence,False)
    assert levels.save_current_level()

assert sequence_editor.open_level_sequence(sequence)
sequence_editor.set_current_time(63)
sequence_editor.force_update()
u.log("BUTCHER_EARTHQUAKE_PREVIEW_OPEN")

