"""Bake the Rogue review for the gameplay animation layer and record dagger docks."""
import json
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/AutoAttackNativeReview"
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name() == "L_RogueFourStances"
assets = u.EditorAssetLibrary
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}
prefix = "Schurken-Vorschau | "
folder = "/Game/Combat/Animations/Rogue/Stances"
review = "/Game/Combat/Previews/"
states = (
    ("City", "1  Stadt", review + "Gladiator/A_Gladiator_City_Draft"),
    ("Field", "2  Ausserhalb", review + "Gladiator/A_Gladiator_Field_Draft"),
    ("Prepare", "3  Annaeherung", review + "Rogue/A_Rogue_Annaeherung"),
    ("Fight", "4  Kampfbereit", None),
)
seq = u.load_asset(review + "Rogue/LS_Rogue_Dolche_Kampfbereit")
s = u.LevelSequenceEditorBlueprintLibrary
assert seq and s.open_level_sequence(seq)
s.set_current_time(0)
s.force_update()
assert assets.save_loaded_asset(seq, True)
binding = u.ControlRigSequencerLibrary.get_control_rigs(seq)[0].proxy
rows = []
for key, title, source in states:
    path = folder + "/A_Rogue_" + key
    clip = u.load_asset(path) if assets.does_asset_exist(path) else None
    if source:
        clip = clip or assets.duplicate_asset(source, path)
    else:
        if not clip:
            reference = u.load_asset(states[2][2])
            factory = u.AnimSequenceFactory()
            factory.set_editor_property("target_skeleton", reference.get_editor_property("skeleton"))
            clip = u.AssetToolsHelpers.get_asset_tools().create_asset("A_Rogue_Fight", folder, u.AnimSequence, factory)
        options = u.AnimSeqExportOption()
        for prop in ("export_morph_targets", "export_attribute_curves", "export_material_curves"):
            options.set_editor_property(prop, False)
        assert u.SequencerTools.export_anim_sequence(world, seq, clip, options, binding, False)
    assert clip and assets.save_loaded_asset(clip, False), key
    docks = []
    for side in ("r", "l"):
        weapon = by_label[f"{prefix}{title} | Dolch {side}"].static_mesh_component
        socket = str(weapon.get_attach_socket_name())
        assert socket == ("hand_" + side if key in ("Prepare", "Fight") else "spine_03"), (key, socket)
        pos = weapon.get_editor_property("relative_location")
        rot = weapon.get_editor_property("relative_rotation")
        values = lambda *items: ",".join(f"{v:.6f}" for v in items)
        docks.append(f'{{TEXT("{socket}"), FVector({values(pos.x,pos.y,pos.z)}), FRotator({values(rot.pitch,rot.yaw,rot.roll)})}}')
    rows.append(f'    {{TEXT("{path}"), {{{", ".join(docks)}}}}},')

mesh = "/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger"
registry = u.AssetRegistryHelpers.get_asset_registry()
deps = registry.get_dependencies(mesh, u.AssetRegistryDependencyOptions(include_hard_package_references=True))
packages = [f"{folder}/A_Rogue_{key}" for key, _, _ in states]
packages += [mesh] + [str(p) for p in deps if str(p).startswith("/Game/")]
(root / "tmp/rogue-runtime-packages.json").write_text(json.dumps(packages, indent=2), encoding="utf-8")
header = root / "unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestRogueStances.inl"
header.write_text("// Generated from L_RogueFourStances by ExportRogueStances.py. Docks are right, left.\n" + "\n".join(rows) + "\n", encoding="utf-8")
s.set_current_time(0)
s.force_update()
u.log("ROGUE_RUNTIME_EXPORTED")
