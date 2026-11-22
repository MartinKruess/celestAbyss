"""Target-local descriptions for the ice-vine preview, in centimeters."""

from typing import NamedTuple


class BindingZone(NamedTuple):
    name: str
    start_bone: str
    end_bone: str
    radius: float
    length: float
    outward_forward: float
    outward_right: float
    start_fraction: float = .24


QUINN_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
GOLEM_MESH = "/Game/StoneGolem/Mesh/SKM_StoneGolem"
WOLF_MESH = "/Game/RigReview/GraywolfWalkTorsoFit/walk_torso_fit/SkeletalMeshes/walk_torso_fit"

PROFILES = {
    QUINN_MESH: (
        BindingZone("Linkes Bein", "foot_l", "calf_l", 7.8, 24, 0, -1),
        BindingZone("Rechtes Bein", "foot_r", "calf_r", 7.8, 24, 0, 1),
        BindingZone("Linker Arm", "hand_l", "lowerarm_l", 6.2, 19, 0, -1),
        BindingZone("Rechter Arm", "hand_r", "lowerarm_r", 6.2, 19, 0, 1),
        BindingZone("Torso", "pelvis", "spine_04", 19.3, 35, 1, 0),
    ),
    # The source golem faces the actor's +Y axis and has its left limbs along +X.
    GOLEM_MESH: (
        BindingZone("Linkes Bein", "foot_l", "calf_l", 12, 34, 1, 0),
        BindingZone("Rechtes Bein", "foot_r", "calf_r", 12, 34, -1, 0),
        BindingZone("Linker Arm", "hand_l", "lowerarm_l", 11, 23, 1, 0),
        BindingZone("Rechter Arm", "hand_r", "lowerarm_r", 11, 23, -1, 0),
        BindingZone("Torso", "spine_01", "spine_05", 28, 32, 0, 1, .35),
    ),
    # The wolf dimensions refer to the 122 cm placement in its walk review.
    WOLF_MESH: (
        BindingZone("Linkes Vorderbein", "leg_front_left_ankle", "leg_front_left_bot0", 4.5, 15, 1, 0),
        BindingZone("Rechtes Vorderbein", "leg_front_right_ankle", "leg_front_right_bot0", 4.5, 15, -1, 0),
        BindingZone("Linkes Hinterbein", "leg_hind_left_ankle", "leg_hind_left_bot0", 5, 15, 1, 0),
        BindingZone("Rechtes Hinterbein", "leg_hind_right_ankle", "leg_hind_right_bot0", 5, 15, -1, 0),
        BindingZone("Schwanz", "tail2", "tail0", 4, 17, 0, -1),
    ),
}
