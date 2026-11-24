"""Preview Assimilation with Heilung's native particles and a mana palette."""

import unreal as u


FINISH = 1.65
HEALING_FINISH = 1.2
FADE_START = .25


class AssimilationPreview:
    def __init__(self, actors, origin):
        self.editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        healing = u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual")
        assert healing
        self.anchor = actors.spawn_actor_from_class(u.TargetPoint, origin)
        self.anchor.set_actor_label("Assimilation – Anker")
        self.effect = actors.spawn_actor_from_class(healing, origin)
        self.effect.set_actor_label("Assimilation – Manapartikel")
        self.effect.start(self.anchor, 0, HEALING_FINISH)

        mana_blue = u.LinearColor(.10, .53, 1.8, 1)
        plus_blue = u.LinearColor(.40, 1.04, 1.95, 1)
        self.palette = []
        for component in self.effect.get_components_by_class(u.InstancedStaticMeshComponent):
            material = component.get_material(0)
            assert isinstance(material, u.MaterialInstanceDynamic)
            self.palette.append((material, plus_blue if component.get_name() == "Symbol" else mana_blue))
        assert len(self.palette) == 4

    def update(self, age):
        active = 0 <= age < FINISH
        self.effect.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            return
        # Start at the same speed as Heilung, then let the particles fade more slowly.
        healing_age = age
        if age > FADE_START:
            healing_age = FADE_START + (age - FADE_START) * (HEALING_FINISH - FADE_START) / (FINISH - FADE_START)
        camera, _ = self.editor.get_level_viewport_camera_info()
        self.effect.preview_at(healing_age, camera)
        # PreviewAt refreshes the original material parameters on every update.
        for material, tint in self.palette:
            material.set_vector_parameter_value("Tint", tint)
