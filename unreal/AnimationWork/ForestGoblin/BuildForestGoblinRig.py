"""Fit the Forest Goblin bind pose and bake clips sampled from Unreal's humanoid animations."""

import argparse
import heapq
import json
import math
import struct

import numpy as np


# Coordinates are metres in Unreal's +X forward, +Y right, +Z up space.
BONES = {
    "root": (None, (0, 0, 0)),
    "pelvis": ("root", (-.025, 0, .862)),
    "spine_01": ("pelvis", (-.035, 0, .971)),
    "spine_02": ("spine_01", (-.030, 0, 1.083)),
    "spine_03": ("spine_02", (-.020, 0, 1.206)),
    "neck_01": ("spine_03", (-.016, 0, 1.365)),
    "head": ("neck_01", (-.025, 0, 1.493)),
}
for side, sign in (("l", -1), ("r", 1)):
    chain = (
        ("clavicle", "spine_03", (-.020, .075, 1.317)),
        ("upperarm", f"clavicle_{side}", (-.036, .173, 1.295)),
        ("lowerarm", f"upperarm_{side}", (-.018, .255, 1.053)),
        ("hand", f"lowerarm_{side}", (.002, .309, .800)),
        ("fingers", f"hand_{side}", (.043, .329, .552)),
        ("thigh", "pelvis", (-.042, .110, .864)),
        ("calf", f"thigh_{side}", (-.002, .159, .451)),
        ("foot", f"calf_{side}", (-.042, .176, .125)),
        ("ball", f"foot_{side}", (.122, .210, .036)),
    )
    for name, parent, (x, y, z) in chain:
        BONES[f"{name}_{side}"] = (parent, (x, sign * y, z))
BONES["weapon_r"] = ("hand_r", (.026, .324, .714))

NAMES = list(BONES)
POSITIONS = np.array([bone[1] for bone in BONES.values()])
PARENTS = [None if parent is None else NAMES.index(parent) for parent, _ in BONES.values()]
INDEX = {name: index for index, name in enumerate(NAMES)}
SOURCE_BASIS = np.array([[0., 1, 0], [-1, 0, 0], [0, 0, 1]])
TO_GLTF = [0, 2, 1]
UP = np.array([0., 0, 1])
IDENTITY = np.eye(3)


def read_glb(path):
    raw = path.read_bytes()
    length = struct.unpack_from("<I", raw, 12)[0]
    return json.loads(raw[20:20 + length]), raw[28 + length:]


def mesh_array(doc, payload, index):
    accessor = doc["accessors"][index]
    view = doc["bufferViews"][accessor["bufferView"]]
    dtype = np.dtype({5123: "<u2", 5125: "<u4", 5126: "<f4"}[accessor["componentType"]])
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[accessor["type"]]
    return np.ndarray((accessor["count"], width), dtype=dtype, buffer=payload,
                      offset=view.get("byteOffset", 0) + accessor.get("byteOffset", 0),
                      strides=(view.get("byteStride", width * dtype.itemsize), dtype.itemsize)).copy()


def arm_membership(vertices, triangles, fallback):
    """Separate close surfaces by distance along welded geometry."""
    _, welded = np.unique(np.round(vertices * 100000).astype(np.int32), axis=0, return_inverse=True)
    edges = welded[np.concatenate([triangles[:, [0, 1]], triangles[:, [1, 2]], triangles[:, [2, 0]]])]
    edges = np.unique(np.concatenate([edges, edges[:, ::-1]]), axis=0)
    count = int(welded.max()) + 1
    starts = np.r_[0, np.cumsum(np.bincount(edges[:, 0], minlength=count))]
    points = np.empty((count, 3), dtype=np.float32)
    points[welded] = vertices
    lengths = np.linalg.norm(points[edges[:, 0]] - points[edges[:, 1]], axis=1)
    adjacent = edges[:, 1].tolist()
    lengths = lengths.tolist()
    starts = starts.tolist()
    _, side, height = points.T
    outer = np.abs(side)
    hand_seeds = (outer > .285) & (height > .51) & (height < .97)
    chest_seeds = (outer < .136) & (height > .40) & (height < 1.34)
    chest_seeds |= height > 1.35
    chest_seeds |= height < .45

    def geodesic(seeds):
        distance = [math.inf] * count
        queue = [(0., int(index)) for index in np.flatnonzero(seeds)]
        for _, index in queue:
            distance[index] = 0.
        heapq.heapify(queue)
        while queue:
            cost, vertex = heapq.heappop(queue)
            if cost != distance[vertex]:
                continue
            for edge in range(starts[vertex], starts[vertex + 1]):
                other = adjacent[edge]
                total = cost + lengths[edge]
                if total < distance[other]:
                    distance[other] = total
                    heapq.heappush(queue, (total, other))
        return np.asarray(distance)[welded]

    hand = geodesic(hand_seeds)
    body = geodesic(chest_seeds)
    both = np.isfinite(hand) & np.isfinite(body)
    mask = fallback.copy()
    mask[np.isfinite(hand) & ~np.isfinite(body)] = 1.
    mask[~np.isfinite(hand) & np.isfinite(body)] = 0.
    mask[both] = np.clip(.5 + (body[both] - hand[both] + .042) / .12, 0., 1.)
    return mask


def skin(vertices, triangles):
    """Blend nearby anatomical segments with separation between arms, skirt and legs."""
    x, y, z = vertices.T
    lateral = np.abs(y)
    segments = {
        "pelvis": "spine_01", "spine_01": "spine_02", "spine_02": "spine_03",
        "spine_03": "neck_01", "neck_01": "head",
    }
    for suffix in ("_l", "_r"):
        for parent, child in zip(("upperarm", "lowerarm", "hand"), ("lowerarm", "hand", "fingers")):
            segments[parent + suffix] = child + suffix
        for parent, child in zip(("thigh", "calf", "foot"), ("calf", "foot", "ball")):
            segments[parent + suffix] = child + suffix
    distances = np.full((len(vertices), len(NAMES)), np.inf, dtype=np.float32)
    for index, name in enumerate(NAMES):
        if name == "root" or name == "weapon_r" or name.startswith(("clavicle", "fingers")):
            continue
        start = POSITIONS[index]
        end = POSITIONS[INDEX[segments[name]]] if name in segments else start.copy()
        if name == "head":
            end = start + UP * .22
        if name.startswith("ball_"):
            end = start + np.array([.115, np.sign(start[1]) * .024, -.005])
        direction = end - start
        relative = vertices - start
        t = np.clip(np.sum(relative * direction, axis=1) / max(direction @ direction, .00001), 0, 1)
        distance = np.sum((relative - t[:, None] * direction) ** 2, axis=1)
        if name.startswith(("upperarm", "lowerarm", "hand")):
            side = np.sign(start[1])
            inner = np.interp(z, [.53, .79, 1.05, 1.30], [.245, .239, .179, .107])
            distance += 8 * np.maximum(0., inner - y * side) ** 2
            distance += 6 * np.maximum(0., .49 - z) ** 2
        elif name.startswith(("thigh", "calf", "foot", "ball")):
            side = np.sign(start[1])
            distance += 18 * np.maximum(0., .030 - y * side) ** 2
            distance += 4 * np.maximum(0., z - .97) ** 2
            distance += 8 * np.maximum(0., lateral - .225) ** 2 * (z > .54)
        else:
            arm_edge = np.interp(z, [.53, .79, 1.05, 1.30], [.250, .253, .212, .17])
            distance += 6 * np.maximum(0., lateral - arm_edge) ** 2 * ((z > .5) & (z < 1.29))
            if name == "pelvis":
                # Bind the central hanging fabric to the waist.
                distance *= np.where((lateral < .078) & (z > .25) & (z < .84), .20, 1.)
        distances[:, index] = distance

    weights = (distances + .026 ** 2) ** -2.7
    # Below the shoulder seam, nearby forearms and hanging waist cloth need
    # separate weights even when the bind pose places them close together.
    arm_border = np.interp(z, [.49, .72, .91, 1.05, 1.20], [.260, .251, .239, .214, .181])
    arm_fraction = np.clip((lateral - arm_border + .009) / .018, 0., 1.)
    arm_fraction = arm_membership(vertices, triangles, arm_fraction)
    below_shoulder = np.clip((1.28 - z) / .10, 0., 1.) * (z > .49)
    arms = [i for i, name in enumerate(NAMES) if name.startswith(("upperarm", "lowerarm", "hand"))]
    torso_and_legs = [i for i in range(len(NAMES)) if i not in arms]
    arm_sum = weights[:, arms].sum(axis=1)
    natural_fraction = arm_sum / weights.sum(axis=1)
    arm_fraction = natural_fraction * (1 - below_shoulder) + arm_fraction * below_shoulder
    arm_fraction[z < .49] = 0.
    arm_fraction[z > 1.40] = 0.

    def two_strongest(group, contribution):
        subset = weights[:, group]
        strongest = np.argpartition(subset, -2, axis=1)[:, -2:]
        local = np.take_along_axis(subset, strongest, axis=1)
        local /= local.sum(axis=1, keepdims=True)
        return np.asarray(group)[strongest], local * contribution[:, None]

    arm_joints, arm_weights = two_strongest(arms, arm_fraction)
    other_joints, other_weights = two_strongest(torso_and_legs, 1 - arm_fraction)
    joints = np.concatenate((arm_joints, other_joints), axis=1)
    top = np.concatenate((arm_weights, other_weights), axis=1)
    assert np.isfinite(top).all() and np.allclose(top.sum(axis=1), 1)
    return joints.astype("<u2"), top.astype("<f4")


def quat_matrix(q):
    x, y, z, w = np.asarray(q) / np.linalg.norm(q)
    return np.array([
        [1 - 2 * (y*y + z*z), 2 * (x*y - z*w), 2 * (x*z + y*w)],
        [2 * (x*y + z*w), 1 - 2 * (x*x + z*z), 2 * (y*z - x*w)],
        [2 * (x*z - y*w), 2 * (y*z + x*w), 1 - 2 * (x*x + y*y)],
    ])


def matrix_quat(matrix):
    """Convert an orthonormal matrix using the most stable quaternion component."""
    m = matrix
    candidates = np.array([1 + 2*m[i, i] - np.trace(m) for i in range(3)] + [1 + np.trace(m)])
    winner = int(np.argmax(candidates))
    quat = np.zeros(4)
    q = quat[winner] = math.sqrt(max(candidates[winner], 0)) / 2
    if winner == 3:
        quat[:3] = [m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1]]
        quat[:3] /= 4*q
    else:
        j, k = (winner + 1) % 3, (winner + 2) % 3
        quat[j] = (m[j, winner] + m[winner, j]) / (4*q)
        quat[k] = (m[k, winner] + m[winner, k]) / (4*q)
        quat[3] = (m[k, j] - m[j, k]) / (4*q)
    return quat / np.linalg.norm(quat)


def blend_rotation(matrix, weight):
    quat = matrix_quat(matrix)
    if quat[3] < 0:
        quat = -quat
    return quat_matrix(quat * weight + np.array([0, 0, 0, 1.]) * (1 - weight))


def swing(source, target):
    a = source / np.linalg.norm(source)
    b = target / np.linalg.norm(target)
    cross = np.cross(a, b)
    dot = float(a @ b)
    if dot < -.99999:
        helper = UP if abs(a @ UP) < .99 else np.array([1., 0, 0])
        return quat_matrix([*np.cross(a, helper), 0])
    return quat_matrix([*cross, 1 + dot])


def fix_leg(points, frames, side, ankle, knee_hint, foot_rotation):
    thigh, calf, foot, ball = (INDEX[f"{bone}_{side}"] for bone in ("thigh", "calf", "foot", "ball"))
    upper = POSITIONS[calf] - POSITIONS[thigh]
    lower = POSITIONS[foot] - POSITIONS[calf]
    length_a, length_b = np.linalg.norm(upper), np.linalg.norm(lower)
    axis = ankle - points[thigh]
    length = np.linalg.norm(axis)
    axis /= length
    reach = np.clip(length, abs(length_a - length_b) + .002, length_a + length_b - .003)
    perpendicular = knee_hint - axis * (knee_hint @ axis)
    perpendicular /= max(np.linalg.norm(perpendicular), .00001)
    forward = (length_a**2 - length_b**2 + reach**2) / (2*reach)
    bend = math.sqrt(max(length_a**2 - forward**2, 0))
    points[calf] = points[thigh] + axis * forward + perpendicular * bend
    points[foot] = points[thigh] + axis * reach
    frames[thigh] = swing(upper, points[calf] - points[thigh])
    frames[calf] = swing(lower, points[foot] - points[calf])
    frames[foot] = frames[ball] = foot_rotation
    points[ball] = points[foot] + foot_rotation @ (POSITIONS[ball] - POSITIONS[foot])


def sample_motion(source, label):
    clip = source[label]
    source_frames = clip["frames"]
    duration = clip["duration"]
    travel = label in ("Walk", "Jog")
    rest = source["Idle"]["frames"][0]
    speed = {"Walk": 1.425, "Jog": 2.85}.get(label, 0.)

    def point(sample, bone):
        return SOURCE_BASIS @ np.array(sample[bone][:3]) / 100

    roots = np.array([point(f, "root") for f in source_frames])
    if label in ("Walk", "Jog", "Attack"):
        roots[:, 2] = 0
    stride_scale = speed * duration / max(abs(roots[-1, 0] - roots[0, 0]), .1) if travel else .33
    hips = np.array([point(f, "pelvis") - roots[i] for i, f in enumerate(source_frames)])
    hip_center = hips[:-1].mean(axis=0) if travel else hips[0]
    offset = np.zeros((len(source_frames), len(NAMES), 3))
    rotation = np.zeros((len(source_frames), len(NAMES), 4))
    local_rest = POSITIONS.copy()
    for j, parent in enumerate(PARENTS):
        if parent is not None:
            local_rest[j] -= POSITIONS[parent]
    for i, sample in enumerate(source_frames):
        global_points = POSITIONS.copy()
        global_rotations = np.repeat(IDENTITY[None, :, :], len(NAMES), axis=0)

        def source_delta(name):
            source_rotation = quat_matrix(sample[name][3:])
            base_rotation = quat_matrix(rest[name][3:])
            return SOURCE_BASIS @ (source_rotation @ base_rotation.T) @ SOURCE_BASIS.T

        for j, (name, parent) in enumerate(zip(NAMES, PARENTS)):
            if parent is not None:
                global_points[j] = global_points[parent] + global_rotations[parent] @ local_rest[j]
            if name == "pelvis":
                global_points[j] += (hips[i] - hip_center) * ([.64, .66, .61] if travel else .55)
                if travel:
                    global_points[j, 2] -= .054 if label == "Jog" else .026
            if name in sample and name != "root":
                factor = .64 if name.startswith(("spine", "clavicle", "neck", "pelvis")) else .85
                if label == "Attack" and name in ("upperarm_l", "lowerarm_l", "hand_l"):
                    factor = .55
                global_rotations[j] = blend_rotation(source_delta(name), factor)
            elif parent is not None:
                global_rotations[j] = global_rotations[parent]

        for side in ("l", "r"):
            foot = f"foot_{side}"
            toe = f"ball_{side}"
            home = POSITIONS[INDEX[foot]]
            target = home.copy()
            tip = point(sample, toe)
            ankle = point(sample, foot)
            short = ankle - roots[i]
            knee = point(sample, f"calf_{side}")
            source_hip = point(sample, f"thigh_{side}")
            hint = knee - (source_hip + ankle) * .5
            foot_rotation = IDENTITY
            if travel or label == "Attack":
                tip_direction = tip - ankle
                pitch = np.clip(math.atan2(tip_direction[2], np.linalg.norm(tip_direction[:2])) + .50, -.75, .62)
                # Use sole pitch while retaining the goblin's outward toe angle.
                foot_rotation = quat_matrix([0., -math.sin(pitch/2), 0., math.cos(pitch/2)])
                lateral = -1 if side == "l" else 1
                target[0] += np.clip(short[0] * stride_scale, -.33, .33)
                target[1] += np.clip((short[1] - lateral * .09) * .40, -.07, .07)
                sole_offsets = np.array([[-.080, 0, -.127], [.284, lateral * .046, -.127]])
                clearance = max(0., min(tip[2], ankle[2] - .080) - .019) * (.64 if travel else .24)
                target[2] = clearance - min((foot_rotation @ sole_offsets.T)[2])
            fix_leg(global_points, global_rotations, side, target, hint + np.array([.10, 0, 0]), foot_rotation)

        if label == "Attack":
            # Blend into and out of the locomotion stance for a single clean strike.
            phase = i / (len(source_frames) - 1)
            blend = min(1., phase / .12, (1. - phase) / .18)
            blend = blend * blend * (3. - 2. * blend)
        else:
            blend = 1.
        for j, parent in enumerate(PARENTS):
            if parent is None:
                local_p, local_r = global_points[j], global_rotations[j]
            else:
                inverse = global_rotations[parent].T
                local_p = inverse @ (global_points[j] - global_points[parent])
                local_r = inverse @ global_rotations[j]
            local_p = local_rest[j] + blend * (local_p - local_rest[j])
            q = matrix_quat(blend_rotation(local_r, blend))
            offset[i, j] = local_p[TO_GLTF]
            rotation[i, j] = [-q[0], -q[2], -q[1], q[3]]
            if i and rotation[i, j] @ rotation[i - 1, j] < 0:
                rotation[i, j] *= -1
    if label != "Attack":
        offset[-1] = offset[0]
        rotation[-1] = np.where((rotation[-2] * rotation[0]).sum(axis=1)[:, None] < 0,
                                -rotation[0], rotation[0])
    return np.linspace(0, duration, len(source_frames), dtype="<f4"), offset, rotation


def build(source_path, motions_path, destination):
    original, payload = read_glb(source_path)
    primitive, = original["meshes"][0]["primitives"]
    original_attributes = primitive["attributes"]
    vertices = mesh_array(original, payload, original_attributes["POSITION"])
    vertices[:, 1] -= vertices[:, 1].min()
    vertices *= original["nodes"][0]["scale"][0]
    indices = mesh_array(original, payload, primitive["indices"]).astype("<u4")
    joints, weights = skin(vertices[:, TO_GLTF], indices.reshape(-1, 3))
    doc = {
        "asset": {"version": "2.0", "generator": "CelestAbyss Forest Goblin Rig"},
        "scene": 0, "scenes": [{"nodes": [0, 1]}], "nodes": [{"name": "SKM_ForestGoblin", "mesh": 0, "skin": 0}],
        "meshes": [{"name": "SKM_ForestGoblin", "primitives": []}],
        "buffers": [{}], "bufferViews": [], "accessors": [], "animations": [],
    }
    binary = bytearray()

    def append(values, component, shape, bounds=False):
        values = np.ascontiguousarray(values)
        binary.extend(b"\0" * (-len(binary) % 4))
        view = len(doc["bufferViews"])
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(binary), byteLength=values.nbytes))
        binary.extend(values.tobytes())
        accessor = dict(bufferView=view, componentType=component, count=len(values), type=shape)
        if bounds:
            accessor.update(min=np.atleast_1d(values.min(axis=0)).tolist(),
                            max=np.atleast_1d(values.max(axis=0)).tolist())
        doc["accessors"].append(accessor)
        return len(doc["accessors"]) - 1

    attributes = {"POSITION": append(vertices, 5126, "VEC3", True)}
    for name, shape in (("NORMAL", "VEC3"), ("TEXCOORD_0", "VEC2")):
        attributes[name] = append(mesh_array(original, payload, original_attributes[name]), 5126, shape)
    attributes["JOINTS_0"] = append(joints, 5123, "VEC4")
    attributes["WEIGHTS_0"] = append(weights, 5126, "VEC4")
    doc["meshes"][0]["primitives"].append(dict(attributes=attributes, indices=append(indices, 5125, "SCALAR")))

    matrices = np.repeat(np.eye(4, dtype="<f4")[None, :, :], len(NAMES), axis=0)
    matrices[:, 3, :3] = -POSITIONS[:, TO_GLTF]
    doc["skins"] = [dict(joints=list(range(1, len(NAMES) + 1)), skeleton=1,
                         inverseBindMatrices=append(matrices, 5126, "MAT4"))]
    for j, (name, parent) in enumerate(zip(NAMES, PARENTS)):
        position = POSITIONS[j] if parent is None else POSITIONS[j] - POSITIONS[parent]
        doc["nodes"].append(dict(name=name, translation=position[TO_GLTF].tolist()))
        if parent is not None:
            doc["nodes"][parent + 1].setdefault("children", []).append(j + 1)

    motions = json.loads(motions_path.read_text(encoding="utf-8"))
    for clip in ("Idle", "Walk", "Jog", "Attack"):
        times, positions, quaternions = sample_motion(motions, clip)
        animation = dict(name=f"A_ForestGoblin_{clip}", channels=[], samplers=[])
        time = append(times, 5126, "SCALAR", True)
        for joint in range(len(NAMES)):
            for data, prop, shape in ((positions, "translation", "VEC3"), (quaternions, "rotation", "VEC4")):
                values = data[:, joint].astype("<f4")
                if joint == 0 and np.allclose(values, values[0]):
                    continue
                animation["channels"].append(dict(sampler=len(animation["samplers"]),
                                                   target=dict(node=joint + 1, path=prop)))
                animation["samplers"].append(dict(input=time, output=append(values, 5126, shape),
                                                  interpolation="LINEAR"))
        doc["animations"].append(animation)
        print(f"{clip}: {len(times)} samples, {times[-1]:.3f}s")
    doc["buffers"][0]["byteLength"] = len(binary)
    header = json.dumps(doc, separators=(",", ":")).encode()
    header += b" " * (-len(header) % 4)
    destination.write_bytes(struct.pack("<4sII", b"glTF", 2, 28 + len(header) + len(binary))
                            + struct.pack("<I4s", len(header), b"JSON") + header
                            + struct.pack("<I4s", len(binary), b"BIN\0") + binary)
    print(f"{len(vertices)} vertices, {len(NAMES)} bones. Four normalized weights per vertex.")


if __name__ == "__main__":
    from pathlib import Path

    arguments = argparse.ArgumentParser(description=__doc__)
    arguments.add_argument("source", type=Path)
    arguments.add_argument("sampled_motions", type=Path)
    arguments.add_argument("output", type=Path)
    args = arguments.parse_args()
    build(args.source, args.sampled_motions, args.output)
