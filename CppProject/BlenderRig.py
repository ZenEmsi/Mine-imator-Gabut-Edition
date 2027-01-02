"""Executed only by Blender in background mode."""
import bpy
import numpy as np
import io
import itertools
import json
import math
import sys
import struct
import tempfile
import uuid
from functools import partial
from pathlib import Path
from mathutils import Euler, Matrix, Vector
from mathutils.kdtree import KDTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.dont_write_bytecode = True
import BlenderGraph
import BlenderMaterial
import BlenderMesh


def convert(matrix):
    # Both spaces are Z-up. Convert translations to Mine-imator pixels.
    result = matrix.copy()
    result.translation *= 16
    return result


def flat(matrix):
    return [v for column in matrix.transposed() for v in column]


def uid():
    return uuid.uuid4().hex[:16].upper()


def timeline(name, parent, index, template, rest):
    return dict(id=uid(), name=name, parent=parent, parent_tree_index=index,
                type="blender_rig" if parent == "root" else "blender_bone", temp=template, has_temp=True, animated=True,
                tree_extend=True, scale_resize=False, default_values={}, keyframes={"0": {}},
                inherit=dict(position=True, rotation=True, scale=True, rot_point=False),
                rig_rest=json.dumps(flat(convert(rest)), allow_nan=False))


def register_rig_properties(arm):
    """Stand in for the rig's add-on so that its drivers evaluate.

    The add-on is not loaded under --factory-startup. Without its properties
    the drivers that show, hide and shape the face are invalid.
    """
    for key, value in list(arm.items()):
        kind = {bool: bpy.props.BoolProperty, int: bpy.props.IntProperty,
                float: bpy.props.FloatProperty}.get(type(value))
        if kind is None or not key.isidentifier() or key.startswith("_") or hasattr(bpy.types.Object, key):
            continue
        setattr(bpy.types.Object, key, kind())
        setattr(arm, key, value)
    for blocks in (bpy.data.objects, bpy.data.meshes, bpy.data.lattices, bpy.data.shape_keys,
                   bpy.data.armatures, bpy.data.materials):
        for block in blocks:
            tree = getattr(block, "node_tree", None)
            for owner in (block, tree):
                animation = owner and owner.animation_data
                for curve in (animation.drivers if animation else []):
                    # Assigning the expression makes Blender validate it again
                    if curve.driver.type == "SCRIPTED":
                        curve.driver.expression = curve.driver.expression
                    # The other types are validated through their variables
                    elif not curve.driver.is_valid:
                        for variable in curve.driver.variables:
                            for target in variable.targets:
                                target.data_path = target.data_path
    for obj in bpy.data.objects:
        obj.update_tag()


# Ice Cube settings that stay adjustable in the editor: name, smallest and largest
# value, step and the names of the choices. A step of 1 makes a switch
SETTINGS = {
    "arm_type": ("Arm type", 0, 2, 1, ("Wide", "Slim", "Thin")),
    "left_fingers": ("Left fingers", 0, 1, 1, ()),
    "right_fingers": ("Right fingers", 0, 1, 1, ()),
    "bend_smoothness": ("Bend smoothness", -.1, 1, .01, ()),
    "body_bend_shape": ("Body bend shape", 0, 1, .01, ()),
    "body_squish": ("Body squish", 0, 1, 1, ()),
    "minecraft_accurate_scaling": ("Minecraft scale", 0, 1, 1, ()),
    "head_squish": ("Head squish", 0, 1, 1, ()),
    "blush_strength": ("Blush", 0, 1, .01, ()),
    "eyelashes_lower": ("Lower eyelashes", 0, 2, 1, ("None", "Standard", "Bushy")),
    "blink_position": ("Blink position", 0, .5, .01, ()),
    "fluid_face_strength": ("Fluid face", 0, 1, .01, ()),
    "tongue": ("Show tongue", 0, 1, 1, ()),
    "round_jaw": ("Round jaw", 0, 1, 1, ()),
    "jaw_strength": ("Jaw strength", 0, 1, .01, ()),
    "jaw_shape": ("Jaw shape", 0, 1, .01, ()),
    "o_mouth_shape": ("O mouth shape", 0, 1, 1, ()),
    "cartoon_mouth": ("Cartoon mouth", 0, 1, 1, ()),
    "lipstick": ("Lipstick", 0, 1, 1, ()),
    "lipstick_thickness": ("Lipstick thickness", 0, 2, .01, ()),
    "emotion_eye_shape": ("Eye symbol", 0, 6, 1, ("None", "Dizzy", "X", "Happy", "Dollar", "Star", "Heart")),
    "emotion_anger": ("Anger", 0, 1, 1, ()),
    "emotion_eyebags": ("Eyebags", 0, 1, 1, ()),
    "left_tear": ("Left tear", 0, 1, .01, ()),
    "right_tear": ("Right tear", 0, 1, .01, ()),
}
# Lines around an eye. Those of one side share a property with a bit for each
LINES = {"eye_shocked": "Eye shocked", "eye_line": "Eye line", "eye_point": "Eye point",
         "eyebrow_shocked": "Brow shocked", "eyebrow_line": "Brow line", "eyebrow_line_U": "Upper brow line",
         "eyebrow_point": "Brow point"}
# Settings that are on while the rig is read, so that everything they show exists
SHOWN = {"left_fingers", "right_fingers", "body_squish", "head_squish", "blush_strength", "tongue", "lipstick",
         "emotion_anger", "emotion_eyebags", "left_tear", "right_tear"}


class Channels(list):
    """Properties of an exported Ice Cube rig, found by the setting they stand for."""

    def add(self, key, name, low, high, initial, step=.01, **more):
        self.append(dict(key=key, name=name, low=low, high=high, initial=initial, step=step, **more))
        return len(self) - 1

    def find(self, key):
        return next((i for i, item in enumerate(self) if item.get("key") == key), -1)

    def condition(self, setting, values):
        """What a property has to be for one of these values of a setting: the
        property, and a mask of its values (0), a bit in it (1) or its lower bound (2)."""
        name, _, side = setting.removeprefix("emotion_").rpartition("_")
        if name in LINES:
            return [self.find("emotion_lines_" + side), 1, list(LINES).index(name)]
        index = self.find(setting)
        if self[index]["step"] != 1:
            return [index, 2, 0]
        return [index, 0, sum(1 << value for value in values)]

    def gain(self, **ends):
        """Factors that fade a recorded shape from nothing to all of it."""
        return [[self.find(key), *ends[key]] for key in ends if self.find(key) >= 0]


def choose(arm, **values):
    """Change settings of the rig, those it does not have are left out."""
    for key, value in values.items():
        if key in arm:
            value = type(arm[key])(value)
            arm[key] = value
            # Drivers may read the registered property instead of the custom one
            if hasattr(arm, key):
                setattr(arm, key, value)
    arm.update_tag()


def live_settings(arm):
    """Properties for the settings of a rig, which then goes to the state it is recorded in.

    Returns them with the values that the rig has while it is recorded.
    """
    channels, neutral = Channels(), {}
    for key, (name, low, high, step, choices) in SETTINGS.items():
        if key in arm:
            channels.add(key, name, low, high, min(max(float(arm[key]), low), high), step,
                         **(dict(choices=choices) if choices else {}))
            neutral[key] = int(key in SHOWN)
    for side, name in (("L", "Left"), ("R", "Right")):
        keys = [f"emotion_{line}_{side}" for line in LINES]
        if all(key in arm for key in keys):
            channels.add("emotion_lines_" + side, name + " emotion lines", 0, (1 << len(keys)) - 1,
                         sum(1 << i for i, key in enumerate(keys) if arm[key]), 1, choices=list(LINES.values()), flags=True)
            neutral.update(dict.fromkeys(keys, 1))
    choose(arm, **neutral)
    bpy.context.view_layer.update()
    return channels, neutral


def setting_drivers(obj, arm, known):
    """Drivers that show an object or run one of its masks and welds, with the settings they depend on."""
    for curve in list(obj.animation_data.drivers) if obj.animation_data else []:
        modifier = None
        if curve.data_path.startswith("modifiers[") and curve.data_path.endswith(".show_viewport"):
            modifier = obj.modifiers.get(curve.data_path.split('"')[1])
            if not modifier or modifier.type not in {"MASK", "WELD"}:
                continue
        elif curve.data_path not in {"hide_viewport", "hide_render"}:
            continue
        keys = {t.data_path.strip('[]"') for v in curve.driver.variables for t in v.targets if t.id == arm}
        if keys & known:
            yield curve, modifier, keys & known


def reveal_variants(scene, arm, channels, neutral):
    """Show everything that the settings of the rig switch between, at the same time.

    Returns the meshes of the rig in scene order with the conditions under
    which each of them appears, and the masks that hide a part of a mesh with
    the conditions for that part.
    """
    known = set(neutral) | ({"eyelashes"} if "eyelashes" in arm else set())
    states = {}

    def meshes(**state):
        key = tuple(sorted(state.items()))
        if key not in states:
            choose(arm, **{**neutral, **state})
            bpy.context.view_layer.update()
            graph = bpy.context.evaluated_depsgraph_get()
            states[key] = {o for o in associated_meshes(scene, arm, set())
                           if o not in driven or o.evaluated_get(graph).data.polygons}
        return states[key]

    def values(key, alone):
        if key == "emotion_eye_shape" and not alone:
            return 0, 1
        return range(len(SETTINGS[key][4]) or 2) if key in SETTINGS else (0, 1)

    driven = {o for o in scene.objects if o.type == "MESH" and any(m and m.type == "WELD" for _, m, _ in setting_drivers(o, arm, known))}
    lashes = arm.get("eyelashes")
    found, masks = {}, {}
    for obj in [o for o in scene.objects if o.type == "MESH"]:
        drivers = list(setting_drivers(obj, arm, known))
        keys = sorted(set().union(*(k for _, modifier, k in drivers if not modifier or modifier.type == "WELD")))
        style = {}
        if "eyelashes" in keys:
            # The panel already switches these, so they only depend on the rest
            if obj.name not in LASH_STYLES:
                continue
            style["eyelashes"] = LASH_STYLES.index(obj.name) + 1
            keys.remove("eyelashes")
        shown = [state for state in itertools.product(*(values(key, len(keys) == 1) for key in keys))
                 if obj in meshes(**dict(zip(keys, state)), **style)]
        if not shown:
            continue
        when = []
        for i, key in enumerate(keys):
            used, every = {state[i] for state in shown}, set(values(key, len(keys) == 1))
            if used != every:
                if key == "emotion_eye_shape" and 1 in used and len(keys) > 1:
                    used |= set(range(2, 7))
                when.append(channels.condition(key, used))
        found[obj] = when
        masks[obj] = [(modifier, next(iter(k))) for _, modifier, k in drivers
                      if modifier and modifier.type == "MASK" and len(k) == 1]
    # Masks hide their part either while a setting is off or while it is on
    sides = {}
    for value in (0, 1):
        choose(arm, **{key: value for items in masks.values() for _, key in items})
        bpy.context.view_layer.update()
        for obj, items in masks.items():
            shown = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).modifiers
            for modifier, _ in items:
                sides[obj, modifier.name, value] = shown[modifier.name].show_viewport
    parts = {}
    for obj, items in masks.items():
        for modifier, key in items:
            used = {value for value in (0, 1) if not sides[obj, modifier.name, value]}
            if len(used) == 1:
                if key == "emotion_eye_shape" and 1 in used:
                    used |= set(range(2, 7))
                parts.setdefault(obj, []).append((modifier, channels.condition(key, used)))
    for obj in found:
        for path, modifier in [(curve.data_path, modifier) for curve, modifier, _ in setting_drivers(obj, arm, known)]:
            obj.driver_remove(path)
            if modifier:
                modifier.show_viewport = False
            else:
                setattr(obj, path, False)
        obj.update_tag()
    choose(arm, **neutral, **({} if lashes is None else dict(eyelashes=lashes)))
    bpy.context.view_layer.update()
    return found, parts


def masked_faces(obj, masks):
    """Conditions of every evaluated face that one of the masks would take away."""
    mesh = obj.data
    origin = mesh.attributes.new("mi_origin", "FLOAT_VECTOR", "POINT")
    origin.data.foreach_set("vector", np.random.default_rng(0).random(len(mesh.vertices) * 3).astype(np.float32))

    def faces():
        bpy.context.view_layer.update()
        source = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = source.to_mesh()
        marks = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
        mesh.attributes["mi_origin"].data.foreach_get("vector", marks)
        found = [tuple(face.vertices) for face in mesh.polygons]
        source.to_mesh_clear()
        return marks.reshape(-1, 3), found

    marks, all_faces = faces()
    tree = KDTree(len(marks))
    for i, mark in enumerate(marks):
        tree.insert(mark, i)
    tree.balance()
    result = [() for _ in all_faces]
    for modifier, condition in masks:
        modifier.show_viewport = True
        kept_marks, kept = faces()
        modifier.show_viewport = False
        same = [tree.find(mark)[1] for mark in kept_marks]
        left = {frozenset(same[i] for i in face) for face in kept}
        for i, face in enumerate(all_faces):
            if frozenset(face) not in left:
                result[i] += (tuple(condition),)
    mesh.attributes.remove(mesh.attributes["mi_origin"])
    bpy.context.view_layer.update()
    return result


def head_mesh(obj, arm):
    """True for meshes deformed by the Head bone or one of its children."""
    def under_head(bone):
        while bone:
            if bone.name == "Head":
                return True
            bone = bone.parent
        return False
    return any(under_head(arm.data.bones.get(g.name)) for g in obj.vertex_groups)


def first_image(material):
    """The image node to read texture coordinates from, and the groups around it."""
    tree = material.node_tree if material and material.use_nodes else None
    image = next((n for n in tree.nodes if n.bl_idname == "ShaderNodeTexImage"), None) if tree else None
    return (image, []) if image else None


def shader_uvs(mesh, image_of=first_image):
    """Texture coordinate of every loop as the material's image node reads it.

    Ice Cube keeps the skin still on a moving face by mixing UV maps in the
    material, so the active UV map alone stretches with the mouth.
    """
    active = mesh.uv_layers.active
    if not active:
        return []
    count = len(mesh.loops)

    def numbers(items, name, width):
        data = np.empty(len(items) * width, dtype=np.float32)
        items.foreach_get(name, data)
        return data.reshape(-1, width)

    def uv_map(layer):
        return np.hstack((numbers(layer.data, "uv", 2), np.zeros((count, 1), np.float32)))

    def vector(value):
        value = np.asarray(value, np.float32)
        if value.ndim == 2:
            return value
        if value.ndim == 1 and len(value) == count:
            return np.repeat(value[:, None], 3, axis=1)
        return np.broadcast_to(np.resize(value, 3), (count, 3))

    def number(value):
        value = np.asarray(value, np.float32)
        if value.ndim == 2:
            return value[:, :3].mean(axis=1)
        return value if value.ndim == 0 else value[:3].mean() if len(value) != count else value

    cache = {}

    def read(socket, stack):
        if not socket.is_linked:
            value = socket.default_value
            return value if isinstance(value, (int, float)) else list(value)[:3]
        link = socket.links[0]
        node, out = link.from_node, link.from_socket
        key = (node.as_pointer(), out.identifier, tuple(g.as_pointer() for g in stack))
        if key not in cache:
            cache[key] = output(node, out, stack)
        return cache[key]

    def output(node, out, stack):
        kind = node.bl_idname
        inputs = [s for s in node.inputs if s.enabled]

        def value(index):
            return read(inputs[index], stack)

        if kind == "NodeReroute":
            return value(0)
        if kind == "ShaderNodeUVMap":
            return uv_map(mesh.uv_layers.get(node.uv_map) or active)
        if kind == "ShaderNodeTexCoord" and out.name == "UV":
            return uv_map(next((l for l in mesh.uv_layers if l.active_render), active))
        if kind == "ShaderNodeAttribute":
            attribute = mesh.attributes.get(node.attribute_name)
            if not attribute:
                return 0.
            name, width = dict(FLOAT=("value", 1), FLOAT2=("vector", 2), FLOAT_VECTOR=("vector", 3)).get(
                attribute.data_type, ("color", 4))
            if width == 4 and attribute.data_type not in {"FLOAT_COLOR", "BYTE_COLOR"}:
                raise NotImplementedError(attribute.data_type)
            color = np.resize(numbers(attribute.data, name, width).T, (3, len(attribute.data))).T
            if attribute.domain == "POINT":
                color = color[numbers(mesh.loops, "vertex_index", 1).astype(int)[:, 0]]
            elif attribute.domain == "FACE":
                color = np.repeat(color, numbers(mesh.polygons, "loop_total", 1).astype(int)[:, 0], axis=0)
            elif attribute.domain != "CORNER":
                raise NotImplementedError(attribute.domain)
            return number(color) if out.name in {"Fac", "Alpha"} else color
        if kind == "ShaderNodeGroup":
            end = next(n for n in node.node_tree.nodes if n.bl_idname == "NodeGroupOutput" and n.is_active_output)
            inner = next(s for s in end.inputs if s.identifier == out.identifier)
            return read(inner, stack + [node])
        if kind == "NodeGroupInput":
            outer = next(s for s in stack[-1].inputs if s.identifier == out.identifier)
            return read(outer, stack[:-1])
        if kind == "ShaderNodeMix" and node.data_type == "VECTOR" and node.blend_type == "MIX":
            factor = vector(np.clip(number(value(0)), 0, 1))
            a, b = vector(value(1)), vector(value(2))
            return a + (b - a) * factor
        if kind == "ShaderNodeCombineXYZ":
            return np.stack([np.broadcast_to(number(value(k)), count) for k in range(3)], axis=1)
        if kind == "ShaderNodeMapping" and node.vector_type == "POINT":
            place, turn, size = (read(node.inputs[name], stack) for name in ("Location", "Rotation", "Scale"))
            matrix = np.array(Matrix.LocRotScale(Vector(place), Euler(turn), Vector(size)))
            return vector(read(node.inputs["Vector"], stack)) @ matrix[:3, :3].T + matrix[:3, 3]
        if kind == "ShaderNodeMath" and node.operation == "ROUND":
            return np.floor(number(value(0)) + 0.5)
        if kind == "ShaderNodeMath" and node.operation == "SUBTRACT":
            return number(value(0)) - number(value(1))
        if kind == "ShaderNodeVectorMath":
            # Clamped coordinates land exactly on a pixel border, where the
            # editor would sample the neighbouring part of the skin
            operation = dict(ADD=np.add, MULTIPLY=np.multiply,
                             MINIMUM=lambda x, y: np.minimum(x, y - 1e-4),
                             MAXIMUM=lambda x, y: np.maximum(x, y + 1e-4))
            return operation[node.operation](vector(value(0)), vector(value(1)))
        raise NotImplementedError(kind)

    result = uv_map(active)[:, :2].copy()
    material = np.zeros(len(mesh.polygons), np.int32)
    mesh.polygons.foreach_get("material_index", material)
    used = np.repeat(material, numbers(mesh.polygons, "loop_total", 1).astype(int)[:, 0])
    for index, slot in enumerate(mesh.materials):
        image, groups = image_of(slot) or (None, [])
        if not image or not image.inputs["Vector"].is_linked:
            continue
        try:
            baked = vector(read(image.inputs["Vector"], groups))
        except (NotImplementedError, KeyError, StopIteration):
            continue  # Unknown node setup: keep the active UV map
        result[used == index] = baked[used == index, :2]
    return result


def skin_projection(obj, mesh, relative):
    """UV Project planes of the Ice Cube skin, so the editor can redo them on any pose.

    Each plane maps a rest position (armature space, editor pixels) to the skin
    UV, followed by the clamp the material applies. Returns the planes and the
    plane of every loop (-1 for loops that keep their stored UV).
    """
    tree = next((n.node_tree for slot in obj.material_slots if slot.material and slot.material.use_nodes
                 for n in slot.material.node_tree.nodes
                 if n.type == "GROUP" and n.node_tree and n.node_tree.name.startswith(".SkinUV")), None)
    if not tree:
        return [], []

    def source(socket):
        node = socket.links[0].from_node
        seen = set()
        while node.type == "REROUTE" and node not in seen:
            seen.add(node)
            node = node.inputs[0].links[0].from_node
        return node

    limits = {}
    for node in tree.nodes:
        if node.type == "GROUP" and node.node_tree and node.node_tree.name.startswith(".UVLimits"):
            # The input called Minimum feeds a MINIMUM node: it is the upper bound
            try:
                limits[source(node.inputs["UV"]).uv_map] = (
                    list(node.inputs["Maximum"].default_value)[:2], list(node.inputs["Minimum"].default_value)[:2])
            except (IndexError, KeyError, AttributeError, TypeError):
                continue

    if not mesh.loops:
        return [], []
    points = np.array([relative @ v.co for v in mesh.vertices]) * 16
    loops = np.array([loop.vertex_index for loop in mesh.loops])
    rows = np.c_[points[loops], np.ones(len(loops))]
    planes, owner = [], np.full(len(loops), -1)
    # Same order as the Mix chain in the material: the last mask wins
    for mask_name, uv_name in (("FrontUV", "UVMap.001"), ("LeftUV", "UVMap.002"), ("RightUV", "UVMap.003")):
        mask = mesh.attributes.get(mask_name)
        layer = mesh.uv_layers.get(uv_name)
        if not mask or not layer or uv_name not in limits:
            continue
        if mask.domain != "CORNER" or mask.data_type not in {"FLOAT_COLOR", "BYTE_COLOR"}:
            continue
        used = np.array([item.color[0] > .5 for item in mask.data])
        if not used.any():
            continue
        uvs = np.array([item.uv[:] for item in layer.data])
        matrix = np.linalg.lstsq(rows[used], uvs[used], rcond=None)[0]
        if np.abs(rows[used] @ matrix - uvs[used]).max() * 64 > .05:
            continue  # Not a flat projection: keep the stored UVs
        low, high = limits[uv_name]
        owner[used] = len(planes)
        planes.append(dict(u=matrix[:, 0].tolist(), v=matrix[:, 1].tolist(),
                           min=[x + 1e-4 for x in low], max=[x - 1e-4 for x in high]))
    return planes, owner.tolist()


def clamped(point, box):
    return Vector([min(box[1][k], max(box[0][k], point[k])) for k in range(3)]) if box else point


MOUTH_PARTS = ("Mouth", "Jaw", "Teeth", "Tongue")
LINE_PARTS = ("Emotion Lines Left", "Emotion Lines Right")
# Handles that shape the lids of one eye: a whole lid, and its two ends
LID_CONTROLS = tuple(f"{side} Eye {lid}{end}" for side in ("Left", "Right") for lid in ("Upper", "Lower")
                     for end in ("", " 1", " 3"))


def mouth_grid(arm):
    """Mouth Control positions to sample: the limits its constraints respond to."""
    grid = []
    bounds = next((c for c in arm.pose.bones["Mouth Control"].constraints if c.type == "LIMIT_LOCATION"), None)
    for axis in "xy":
        limits = [getattr(c, end + axis) for p in arm.pose.bones for c in p.constraints
                  if c.type == "TRANSFORM" and c.subtarget == "Mouth Control" and c.influence > 0
                  for end in ("from_min_", "from_max_")]
        # Some constraints go on past their own range, up to where the control stops
        if bounds and any(c.type == "TRANSFORM" and c.subtarget == "Mouth Control" and c.influence > 0 and
                          c.map_from == c.map_to == "LOCATION" and c.use_motion_extrapolate
                          for p in arm.pose.bones for c in p.constraints):
            limits += [getattr(bounds, "min_" + axis), getattr(bounds, "max_" + axis)]
        low, high = min(limits, default=0), max(limits, default=0)
        low, high = low if low < 0 else -0.4, high if high > 0 else 0.4
        # Skin coordinates are clamped, so they need samples between the limits
        grid.append(tuple(low * (1 - i / 3) for i in range(3)) + tuple(high * i / 3 for i in range(4)))
    return grid


class FaceSampler:
    """Lets Blender deform the face for a set of control positions.

    The meshes are evaluated in a scene of their own, as everything else in
    the file would be evaluated along with them for every single position.
    """

    def __init__(self, arm):
        self.arm, self.boxes, self.stretching = arm, {}, {}
        self.cutters, self.reach = {}, {}
        self.scene = bpy.data.scenes.new("MI face")
        self.scene.collection.objects.link(arm)
        self.layer = self.scene.view_layers[0]
        self.saved = [(p, p.matrix_basis.copy()) for p in arm.pose.bones]
        for pose, _ in self.saved:
            pose.matrix_basis = Matrix.Identity(4)

    def remove(self):
        for pose, matrix in self.saved:
            pose.matrix_basis = matrix
        self.arm.data.pose_position = "REST"
        bpy.data.scenes.remove(self.scene)
        bpy.context.view_layer.update()

    def evaluated(self, obj, textured):
        source = obj.evaluated_get(self.layer.depsgraph)
        mesh = source.to_mesh()
        matrix = self.arm.matrix_world.inverted() @ source.matrix_world
        points = np.empty((len(mesh.vertices), 3), dtype=np.float32)
        mesh.vertices.foreach_get("co", points.ravel())
        points = points @ np.asarray(matrix.to_3x3()).T + np.asarray(matrix.translation)
        uvs = shader_uvs(mesh) if textured else np.empty((len(mesh.loops), 0))
        source.to_mesh_clear()
        return points, uvs

    def stretches(self, obj):
        """Whether the texture moves over a mesh in a way the editor cannot redo by itself."""
        if obj not in self.stretching:
            self.stretching[obj] = False
            projections = sum(m.type == "UV_PROJECT" for m in obj.modifiers)
            if projections:
                source = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
                mesh = source.to_mesh()
                planes, _ = skin_projection(obj, mesh, self.arm.matrix_world.inverted() @ source.matrix_world)
                self.stretching[obj] = len(planes) < projections
                source.to_mesh_clear()
        return self.stretching[obj]

    def cutter_box(self, mod):
        self.scene.collection.objects.link(mod.object)
        self.arm.data.pose_position = "REST"
        self.layer.update()
        points = self.evaluated(mod.object, False)[0]
        self.scene.collection.objects.unlink(mod.object)
        # Stay just inside the cutter so the surfaces do not flicker
        return ([min(p[k] for p in points) + 0.002 for k in range(3)],
                [max(p[k] for p in points) - 0.002 for k in range(3)])

    def sample(self, objects, control_name, grid, closing=(), turning=False, textured=False, **state):
        """Shapes of some meshes for a grid of control positions, with other settings if given.

        Returns two lists per object for the sampled positions: its vertices
        (rest space, editor pixels) and the texture coordinates of its loops,
        which UV Project modifiers recompute. Objects that change their
        topology on the way are left out. Where the other controls go is
        returned as well. With closing blink controls, a second set of
        positions follows with shut eyes. When turning, the grid holds angles
        around the depth axis instead of positions. Texture coordinates are
        only read when asked for and where they depend on the pose.
        """
        arm = self.arm
        before = {key: arm[key] for key in state}
        choose(arm, **state)
        for obj in objects:
            self.scene.collection.objects.link(obj)
        moving = {o for o in objects if textured and self.stretches(o)}
        shapes, places, changed = self.positions(objects, control_name, grid, closing, turning, moving)
        if changed and control_name == "Mouth Control":
            # Merging and cutting depend on the pose, so leave the mesh whole instead
            for obj in changed:
                for mod in obj.modifiers:
                    if mod.type == "BOOLEAN" and mod.operation == "INTERSECT" and mod.object:
                        self.boxes[obj] = self.reach[obj] = self.cutter_box(mod)
                        self.cutters[obj] = mod.object
                    if mod.type in {"WELD", "BOOLEAN"}:
                        obj.driver_remove(f'modifiers["{mod.name}"].show_viewport')
                        mod.show_viewport = False
            shapes, places, changed = self.positions(objects, control_name, grid, closing, turning, moving)
        choose(arm, **before)
        for obj in objects:
            self.scene.collection.objects.unlink(obj)
        for cutter in {self.cutters[o] for o in objects if o in self.cutters}:
            if cutter.name in self.scene.collection.objects:
                self.scene.collection.objects.unlink(cutter)
        for obj in changed:
            del shapes[obj]
        return shapes, places

    def positions(self, objects, control_name, grid, closing, turning, textured):
        arm, (xs, ys) = self.arm, grid
        head = arm.data.bones["Head"]
        arm.data.pose_position = "REST"
        self.layer.update()
        rest = {o: tuple(map(len, self.evaluated(o, False))) for o in objects}
        for cutter in {self.cutters[o] for o in objects if o in self.cutters}:
            if cutter.name not in self.scene.collection.objects:
                self.scene.collection.objects.link(cutter)
        # Blender leaves hidden objects without their modifiers
        hidden = {o: o.hide_viewport for o in (self.cutters[o] for o in objects if o in self.cutters)}
        for cutter in hidden:
            cutter.hide_viewport = False
        arm.data.pose_position = "POSE"
        control = arm.pose.bones[control_name]
        shapes, changed = {o: ([], []) for o in objects}, set()
        own = {control.name, *(b.name for b in control.bone.children_recursive)}
        followers = [p.name for p in arm.pose.bones if p.custom_shape and p.name not in own]
        places = []
        for shut in (False, True) if closing else (False,):
            for name in closing:
                arm.pose.bones[name].location = (0, -.2 if shut else 0, 0)
            for x, y in ((x, y) for y in ys for x in xs):
                if turning:
                    control.matrix_basis = Matrix.Rotation(math.radians(x), 4, "Z")
                else:
                    control.location = (x, y, 0)
                self.layer.update()
                posed = arm.evaluated_get(self.layer.depsgraph).pose.bones
                # Undo any scale or motion the pose gives the head itself
                to_rest = head.matrix_local @ posed["Head"].matrix.inverted()
                places.append({name: (to_rest @ posed[name].matrix).translation * 16 for name in followers})
                for obj in objects:
                    points, uvs = self.evaluated(obj, obj in textured)
                    if (len(points), len(uvs)) != rest[obj]:
                        changed.add(obj)
                    points = points @ np.asarray(to_rest.to_3x3()).T + np.asarray(to_rest.translation)
                    if obj in self.boxes:
                        low, high = self.boxes[obj]
                        if obj in self.cutters:
                            cut = self.evaluated(self.cutters[obj], False)[0]
                            cut = cut @ np.asarray(to_rest.to_3x3()).T + np.asarray(to_rest.translation)
                            low, high = cut.min(0) + 0.002, cut.max(0) - 0.002
                            self.reach[obj] = (np.minimum(self.reach[obj][0], low).tolist(),
                                               np.maximum(self.reach[obj][1], high).tolist())
                        points = np.clip(points, low, high)
                    shapes[obj][0].append(points * 16)
                    shapes[obj][1].append(uvs)
        for name in (control_name, *closing):
            arm.pose.bones[name].matrix_basis = Matrix.Identity(4)
        for cutter, was in hidden.items():
            cutter.hide_viewport = was
        return shapes, places, changed


def fluid_reach(arm, source, default):
    """How far a control moves before the constraints that follow it stop."""
    limits = [abs(getattr(c, f"from_{end}_{axis}")) for p in arm.pose.bones for c in p.constraints
              if c.type == "TRANSFORM" and c.subtarget == source and c.map_from == "LOCATION"
              for end in ("min", "max") for axis in "xy"]
    return min(max(limits, default=default), .5) or default


def facial_grids(arm, face, channels, when):
    """Record Blender deformations once, in the same order as the exported mesh.

    A recorded grid can depend on settings of the rig, whose gain then fades
    it in. What a setting does to a grid is recorded as one more grid with the
    difference. Returns the grids, where the cutter of the teeth keeps them,
    and how the lids are while the eyes show an emotion.
    """
    grids, lids_shut = [], {}
    names = list(arm.data.bones.keys())
    follows = {channels.find(key) for key in ("eyelashes_lower", "emotion_eyebags", "left_tear", "right_tear")} - {-1}
    lid_parts = [o for o in face if o.name in {"Head", "Eyewhites", "Eyes", *LASH_STYLES, *LINE_PARTS}
                 or any(condition[0] in follows for condition in when.get(o, ()))]
    skin_parts = [o for o in lid_parts if o.name != "Eyes"]
    bare_parts = [o for o in skin_parts if o.name not in LASH_STYLES
                  and not any(channels[c[0]]["key"] == "eyelashes_lower" for c in when.get(o, ()))]
    mouth_parts = ("Head", "Mouth Inside", "Teeth", "Tongue", "Mouth opening", "Upper teeth", "Lower teeth", "Lipstick")
    blinks = [side + " Eye Blink" for side in ("Left", "Right")]
    blinks = blinks if all(b in names and arm.data.bones[b].parent for b in blinks) else []
    sampler = FaceSampler(arm)

    def record(name, extent, parts, closing=(), turning=False, state=None, gain=None, residual=False, more=(), alone=()):
        """Record a control. more holds the effect of settings: their values, the ones to compare with, a gain, the
        objects and the columns and rows that are enough. The gain does not apply to the objects in alone."""
        control = arm.data.bones.get(name)
        parts = [o for o in face if o in parts or o.name in parts]
        more = [(new, old, factors, [o for o in face if o in objects or o.name in objects], picks) for new, old, factors, objects, picks in more
                if all(channels.find(key) >= 0 for key in new)]
        if not control or not (parts or more) or any(channels.find(key) < 0 for key in state or ()):
            return
        limits = (mouth_grid(arm) if extent is None else [tuple(range(-90, 91, 15)), (-1., 0., 1.)] if turning
                  else [(-extent, 0., extent)] * 2)
        samples = {}
        state = state or {}
        every = tuple(tuple(range(len(axis))) for axis in limits)
        everything = [o for o in face if o in parts or any(o in objects for _, _, _, objects, _ in more)]

        def sampled(settings, objects, picks):
            """Shapes at some columns and rows of the grid, from an earlier recording if there is one."""
            plain, key = settings == state, tuple(sorted(settings.items()))
            have = next((axes for other, axes in samples if other == key and all(set(a) <= set(b) for a, b in zip(picks, axes))), None)
            if have is None:
                have = every if plain else picks
                samples[key, have] = {}, []
            shapes, places = samples[key, have]
            missing = [o for o in (everything if plain else objects) if o not in shapes]
            if missing or not places:
                new, places[:] = sampler.sample(missing, name, [[axis[i] for i in pick] for axis, pick in zip(limits, have)],
                                                closing, turning, plain, **settings)
                shapes.update({o: [np.stack(part) for part in parts] for o, parts in new.items()})
            count = len(have[0]) * len(have[1])
            rows = [have[1].index(y) * len(have[0]) + have[0].index(x) for y in picks[1] for x in picks[0]]
            rows = [row + start for start in range(0, len(places), count) for row in rows]
            return {o: [part[rows] for part in shapes[o]] for o in objects if o in shapes}, [places[row] for row in rows]

        def moved(values, count):
            # Every set is relative to its own neutral position
            return values - np.repeat(values[count // 2::count], count, 0)

        def add(settings, other, objects, gain, handled=True, picks=every, **more):
            count = len(picks[0]) * len(picks[1])
            shapes, places = sampled(settings, objects, picks)
            shapes = {o: [moved(part, count) for part in parts] for o, parts in shapes.items()}
            paths = {bone: moved(np.array([place[bone] for place in places]), count) for bone in (places[0] if handled else ())}
            if other is not None:
                less, places = sampled(other, objects, picks)
                shapes = {o: [shapes[o][0] - moved(less[o][0], count), np.empty((len(places), shapes[o][1].shape[1], 0))]
                          for o in shapes if o in less}
                paths = {bone: path - moved(np.array([place[bone] for place in places]), count) for bone, path in paths.items()}
            x, y = ([axis[i] for i in pick] for axis, pick in zip(limits, picks))
            grid = dict(control=names.index(name), parent=names.index(control.parent.name) if control.parent else -1,
                        head=names.index("Head"), turning=turning,
                        x=[v if turning else v*16 for v in x], y=[v*16 for v in y],
                        handles=[dict(bone=names.index(bone), path=[round(float(v), 3) + 0. for v in path.ravel()],
                                      side=int(arm.data.bones[bone].head_local.x < 0))
                                 for bone, path in paths.items() if np.abs(path).max() > .01],
                        # A control keeps its own mappings unless its whole movement is recorded
                        corners=[], slots=[], sides=[], uv_only=residual or other is not None or settings != state,
                        gain=gain or [], bones=set(),
                        blinks=[[names.index(b), names.index(arm.data.bones[b].parent.name)] for b in closing],
                        shapes=[[] for _ in range(count * (2 if closing else 1))], **more)
            grids.append((name, grid, shapes))

        if parts:
            add(state, None, [o for o in parts if o.name not in alone], gain, residual=residual, main=name == "Mouth Control" and not turning and not state)
            if alone:
                add(state, None, [o for o in parts if o.name in alone], [], False)
        for new, old, factors, objects, picks in more:
            picks = picks or every
            add({**state, **new}, None if old is None else {**state, **old}, [o for o in objects if o.name not in alone],
                factors, picks=picks)
            if alone and old is not None:
                add({**state, **new}, {**state, **old}, [o for o in objects if o.name in alone],
                    [f for f in factors if channels[f[0]]["key"] != "emotion_eye_shape"], False, picks)

    def fluid(picks=None, **ends):
        return dict(fluid_face_strength=1), {}, channels.gain(fluid_face_strength=(0, 1), **ends), skin_parts, picks

    # Find the meshes that have to be left whole before recording any of them
    for settings in {}, dict(jaw_strength=1, round_jaw=1, jaw_shape=1), dict(o_mouth_shape=1):
        if all(key in arm for key in settings) and "Mouth Control" in names:
            sampler.sample([o for o in face if o.name in mouth_parts], "Mouth Control",
                           [axis[::3] for axis in mouth_grid(arm)], **settings)
    drawn, calm = dict(cartoon_mouth=(1, 0)), dict(emotion_eye_shape=(1, 0))
    strong = dict(jaw_strength=1)
    # The mouth has seven columns and rows, and most settings act evenly in between
    few, some = (0, 3, 6), (0, 1, 3, 5, 6)
    record("Mouth Control", None, mouth_parts, gain=channels.gain(**drawn), more=[
        (strong, {}, channels.gain(jaw_strength=(0, 1), **drawn), mouth_parts, (few, some)),
        (dict(strong, round_jaw=1), strong, channels.gain(jaw_strength=(0, 1), round_jaw=(0, 1), **drawn), mouth_parts, (few, some)),
        (dict(strong, round_jaw=1, jaw_shape=1), dict(strong, round_jaw=1),
         channels.gain(jaw_strength=(0, 1), round_jaw=(0, 1), jaw_shape=(0, 1), **drawn), mouth_parts, (few, some)),
        (dict(o_mouth_shape=1), {}, channels.gain(o_mouth_shape=(0, 1), **drawn), mouth_parts, (some, some)),
        fluid((few, few), **drawn)])
    cartoon = dict(cartoon_mouth=1) if channels.find("cartoon_mouth") >= 0 else {}
    record("Mouth Control", None, ("Cartoon Mouth",), state=cartoon)
    record("Mouth Control", "turn", ("Cartoon Mouth",), turning=True, state=cartoon)
    record("Tongue Bendy Tail", .1, ("Tongue",))
    for name in ("Left Eyebrow Bend", "Right Eyebrow Bend"):
        record(name, .12, ("Eyebrows", *LINE_PARTS), more=[fluid()])
    record("Eyebrows", .1, ("Eyebrows", *LINE_PARTS), more=[fluid()])
    record("Eyebrow Pos", .4, (), more=[fluid()])
    for name in ("Eyes", "Left Iris", "Right Iris"):
        record(name, fluid_reach(arm, "Left Iris" if name == "Eyes" else name, .1), (), more=[fluid()])
    for name in ("Mouth Left", "Mouth Right"):
        record(name, .12, ("Head", "Lipstick"), residual=True, more=[fluid()])
    for name in ("Mouth Upper", "Mouth Lower"):
        record(name, .12, ("Head", "Lipstick"), residual=True)
    # Showing an emotion keeps the lids closed
    emotion = (dict(emotion_eye_shape=1), None, channels.gain(emotion_eye_shape=(0, 1)), bare_parts, None)
    for name in ("Eyelid Upper Control", "Eyelid Lower Control"):
        # A blink pulls the lids to one line, whatever their own controls do
        record(name, .1, lid_parts, blinks, gain=channels.gain(**calm), more=[emotion])
    for name in LID_CONTROLS:
        record(name, .1, lid_parts, residual=True)
    record("F_Emote", .1, ("Head", "Teeth", "Mouth Inside", "Tongue", "Lipstick"))
    for name in ("Left Eye Blink", "Right Eye Blink"):
        record(name, .2, [*lid_parts, "Eyebrows"], gain=channels.gain(**calm), alone=("Eyebrows",), more=[
            (dict(blink_position=.5), {}, channels.gain(blink_position=(0, .5), **calm), [*lid_parts, "Eyebrows"], None), emotion])
    if channels.find("emotion_eye_shape") >= 0:
        still = [(0.,), (0.,)]
        shut, _ = sampler.sample(bare_parts, "Left Eye Blink", still, emotion_eye_shape=1)
        calm, _ = sampler.sample(bare_parts, "Left Eye Blink", still)
        lids_shut = {o.name: shut[o][0][0] - calm[o][0][0] for o in bare_parts if o in shut and o in calm}
    sampler.remove()
    return grids, sampler.boxes, sampler.reach, lids_shut


def display_scale(arm):
    """The uniform scale the rig shows itself at when posed.

    Ice Cube shrinks itself to Minecraft proportions through a constraint,
    which the rest position leaves out.
    """
    head = arm.data.bones.get("Head")
    if not arm.get("face_rig") or not head:
        return Matrix.Identity(4)
    saved = [(p, p.matrix_basis.copy()) for p in arm.pose.bones]
    for pose, _ in saved:
        pose.matrix_basis = Matrix.Identity(4)
    arm.data.pose_position = "POSE"
    bpy.context.view_layer.update()
    shown = arm.pose.bones["Head"].matrix @ head.matrix_local.inverted()
    for pose, matrix in saved:
        pose.matrix_basis = matrix
    arm.data.pose_position = "REST"
    bpy.context.view_layer.update()
    scale = shown.to_scale()
    uniform = Matrix.Scale(scale.x, 4)
    # Anything other than a plain resize about the origin is left alone
    if max(abs(shown[r][c] - uniform[r][c]) for r in range(4) for c in range(4)) > 1e-4:
        return Matrix.Identity(4)
    return uniform


def shown_world(arm):
    """Where the armature appears when posed, following the rig it belongs to."""
    top = arm
    while top.parent and top.parent.type == "ARMATURE":
        top = top.parent
    return top.matrix_world @ display_scale(top) @ top.matrix_world.inverted() @ arm.matrix_world


def finger_constraints(arm):
    """Transformation constraints that pose the fingers, in evaluation order."""
    names = [b.name for b in arm.data.bones]
    index = {name: i for i, name in enumerate(names)}
    found = {}
    for pose in arm.pose.bones:
        maps = []
        for c in pose.constraints:
            if (c.type != "TRANSFORM" or c.target != arm or "Finger" not in c.subtarget or c.subtarget not in index
                    or c.mute or c.influence <= 0 or c.owner_space != "LOCAL" or c.target_space != "LOCAL"
                    or c.map_from not in {"LOCATION", "ROTATION"} or c.map_to not in {"LOCATION", "ROTATION"}
                    or (c.mix_mode_rot if c.map_to == "ROTATION" else c.mix_mode) != "ADD"):
                continue
            ends = []
            for side, kind in (("from", c.map_from), ("to", c.map_to)):
                suffix = "_rot" if kind == "ROTATION" else ""
                for limit in ("min", "max"):
                    ends.append([getattr(c, f"{side}_{limit}_{axis}{suffix}") for axis in "xyz"])
            source = arm.data.bones[c.subtarget]
            maps.append(dict(source=index[source.name],
                             source_rotation=c.map_from == "ROTATION", rotation=c.map_to == "ROTATION",
                             axes=["XYZ".index(getattr(c, f"map_to_{axis}_from")) for axis in "xyz"],
                             source_min=ends[0], source_max=ends[1], target_min=ends[2], target_max=ends[3],
                             extrapolate=c.use_motion_extrapolate, influence=c.influence))
        if maps:
            found[pose.name] = maps
    # A bone is posed after its controls and after its parents
    ordered, visited = [], set()

    def visit(name):
        if name in visited:
            return
        visited.add(name)
        bone = arm.data.bones[name]
        if bone.parent:
            visit(bone.parent.name)
        for item in found.get(name, []):
            visit(names[item["source"]])
        if name in found:
            ordered.append(dict(bone=index[name], maps=found[name]))

    for name in found:
        visit(name)
    return ordered


def cages(obj, arm):
    for mod in obj.modifiers:
        if mod.type == "LATTICE" and mod.object and mod.show_viewport:
            lat = mod.object
            if any(m.type == "ARMATURE" and m.object == arm for m in lat.modifiers):
                yield lat


def lattice_weights(lat, point):
    """Lattice points that move a place in lattice space, with their share."""
    grid = lat.data
    dims = grid.points_u, grid.points_v, grid.points_w
    modes = grid.interpolation_type_u, grid.interpolation_type_v, grid.interpolation_type_w
    start, end = grid.points[0].co, grid.points[-1].co
    axes = []
    for k in range(3):
        x = (point[k]-start[k])*(dims[k]-1)/(end[k]-start[k]) if end[k] != start[k] else 0
        i = math.floor(x)
        t = x-i
        if modes[k] == "KEY_BSPLINE":
            coeff = [(1-t)**3/6, (4-6*t*t+3*t**3)/6, (1+3*t+3*t*t-3*t**3)/6, t**3/6]
            i -= 1
        else:
            coeff = [1-t, t]
        axes.append([(max(0, min(dims[k]-1, i+j)), w) for j, w in enumerate(coeff) if w > 0])
    return [(x + dims[0]*(y + dims[1]*z), a*b*c) for z, c in axes[2] for y, b in axes[1] for x, a in axes[0]]


def bend_fix(lat):
    """Lattice with a shape key that straightens the crease of a bent limb, that key and its strength."""
    for mod in lat.modifiers:
        if mod.type != "LATTICE" or not mod.object:
            continue
        keys = mod.object.data.shape_keys
        # An armature modifier without groups does nothing
        if keys and len(keys.key_blocks) == 2 and not mod.object.vertex_groups and all(
                m.type == "ARMATURE" for m in mod.object.modifiers):
            return mod.object, keys.key_blocks[1], mod.strength
        found = bend_fix(mod.object)
        if found:
            return found
    return None


def cage_sampler(lat, arm, indices, torso=-1):
    """Describe how the bones move points inside a lattice, exactly like Blender does.

    Every lattice point moves from its own place, so a point of the mesh gets an
    anchor per bone besides the weight. Returns a function for a place in armature
    space that gives [(bone, weight, anchor, bend)], where bend is how the crease
    correction of the limb moves the anchor. The torso bends along its length, so
    each row of its lattice keeps an anchor of its own.
    """
    to_arm = arm.matrix_world.inverted() @ lat.matrix_world
    to_lat = to_arm.inverted()

    def group(name):
        return lat.vertex_groups[name].index if name in lat.vertex_groups else None

    # A second lattice takes over some of the points, the others follow bones themselves
    inner = next((m for m in lat.modifiers if m.type == "LATTICE" and m.object and m.strength > 0 and m.vertex_group and
                  any(n.type == "ARMATURE" and n.object == arm for n in m.object.modifiers)), None)
    below = cage_sampler(inner.object, arm, indices, torso) if inner else None
    mask = group(inner.vertex_group) if inner else None
    names = {g.index: indices[g.name] for g in lat.vertex_groups if g.name in indices}
    fix = bend_fix(lat) if not inner else None
    points = []
    for number, point in enumerate(lat.data.points):
        place = to_arm @ point.co
        if inner and any(g.group == mask and g.weight > .5 for g in point.groups):
            points.append(below(place))
            continue
        bend = Vector((0, 0, 0))
        if fix:
            other, key, strength = fix
            local = other.matrix_world.inverted() @ lat.matrix_world
            moved = strength * sum((w*(key.data[i].co - key.relative_key.data[i].co)
                         for i, w in lattice_weights(other, local @ point.co)), Vector((0, 0, 0)))
            bend = (to_arm @ local.inverted()).to_3x3() @ moved
        entries = [(names[g.group], g.weight) for g in point.groups if g.group in names and g.weight > 0]
        total = sum(w for _, w in entries)
        points.append([(i, w/total, place, bend) for i, w in entries])

    def sample(place):
        merged = {}
        for number, share in lattice_weights(lat, to_lat @ place):
            for bone, weight, anchor, bend in points[number]:
                key = bone, round(anchor.z, 4) if bone == torso else 0
                old = merged.setdefault(key, [0, Vector((0, 0, 0)), Vector((0, 0, 0))])
                old[0] += share*weight
                old[1] += share*weight*anchor
                old[2] += share*weight*bend
        return [(key[0], w, a/w, b/w) for key, (w, a, b) in merged.items() if w > 1e-6]
    return sample


def associated_meshes(scene, arm, warnings):
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in scene.objects:
        if obj.type != "MESH" or obj.hide_render or not obj.visible_get():
            continue
        direct = obj.find_armature()
        rigid = obj.parent == arm and obj.parent_type == "BONE"
        if direct != arm and not rigid and (direct or not any(cages(obj,arm))):
            continue
        # A disabled mask can collapse an entire accessory. Geometry nodes
        # may instead return instances, for which we keep the source surface.
        if not any(m.type == "NODES" for m in obj.modifiers) and not obj.evaluated_get(graph).data.polygons:
            warnings.add("Empty evaluated meshes were skipped.")
            continue
        yield obj


def diffuse_image(obj):
    for slot in obj.material_slots:
        mat = slot.material
        if mat and mat.use_nodes:
            for node in mat.node_tree.nodes:
                if node.type == "TEX_IMAGE" and node.image and node.image.has_data:
                    return node.image
                if node.type == "TEX_IMAGE" and node.image and node.image.size[0]:
                    return node.image
    return None


def save_skin(image, path):
    if image.packed_file and image.packed_file.data.startswith(b"\x89PNG"):
        path.write_bytes(image.packed_file.data)
    else:
        scene = bpy.context.scene
        scene.view_settings.view_transform = "Standard"
        scene.render.image_settings.file_format = "PNG"
        scene.render.image_settings.color_mode = "RGBA"
        image.save_render(str(path), scene=scene)



PANEL = ("Face Panel", "Left Eye Blink", "Right Eye Blink", "Mouth Control",
         "Round Mouth Left", "Round Mouth Right", "F_Emote",
         "Teeth Upper M", "Teeth Lower M", "Tongue Bendy Tail")
BANDS = ("Teeth Upper", "Teeth Lower", "Tongue Bendy")


def node_image(node):
    """Image of a node with its pixels loaded, or None."""
    image = node.image if node.type == "TEX_IMAGE" else None
    if not image:
        return None
    if image.size[0] and image.has_data:
        return image
    # Blender can leave a packed FILE image without decoded pixel
    # data after opening another add-on's .blend. Re-load its packed
    # bytes from a temporary file instead of treating it as missing.
    packed = image.packed_file
    if packed and packed.size:
        path = None
        try:
            with tempfile.NamedTemporaryFile(suffix=Path(image.filepath).suffix or ".png", delete=False) as handle:
                path = Path(handle.name)
                handle.write(packed.data)
            loaded = bpy.data.images.load(str(path), check_existing=False)
            node.image = loaded
            return loaded
        except Exception:
            pass
        finally:
            if path:
                path.unlink(missing_ok=True)
    # Add-on .blend files can retain absolute texture paths from the
    # author's machine. Resolve same-named bundled images beside the
    # project before reporting them missing.
    if image.source == "FILE" and bpy.data.filepath:
        candidate = Path(bpy.data.filepath).parent / Path(bpy.path.basename(image.filepath))
        if candidate.is_file():
            try:
                image = bpy.data.images.load(str(candidate), check_existing=False)
                node.image = image
            except Exception:
                pass
            if image.size[0] and image.has_data:
                return image
    return None


def material_image(mat):
    nodes = mat.node_tree.nodes if mat and mat.use_nodes else []
    return next((image for image in map(node_image, nodes) if image), None)


def missing_material_image(mat):
    material_image(mat)
    if mat and mat.use_nodes:
        for node in mat.node_tree.nodes:
            image = node.image if node.type == "TEX_IMAGE" else None
            if image and image.source == "FILE" and (not image.has_data or not image.size[0]):
                return image
    return None


def material_color(mat):
    color = tuple(mat.diffuse_color) if mat else (1, 1, 1, 1)
    try:
        color = tuple(next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"].default_value)
    except (AttributeError, StopIteration, KeyError):
        pass
    return color


def save_material_texture(mat, path):
    """Write one texture per material; never combine face materials into an atlas."""
    image = material_image(mat)
    if image:
        try:
            save_skin(image, path)
            return image.name
        except Exception:
            pass
    image = bpy.data.images.new("MI material color", 1, 1, alpha=True, float_buffer=False)
    image.pixels[:] = material_color(mat)
    save_skin(image, path)
    bpy.data.images.remove(image)
    return ""


# Keep the order in step with the eye style names in the editor. Sockets of the
# eye node group: 9 pupil, 10/11 pupil size, 18 and 25 the two sparkles
EYE_STYLES = (
    ("Original", {}, None),
    ("Double sparkle", {18: True, 25: True}, None),
    ("Star sparkle", {18: False, 25: False}, "star"),
    ("Big pupil", {10: .8, 11: .8}, None),
    ("Small pupil", {10: .25, 11: .25}, None),
    ("No pupil", {9: False}, None),
    ("Heart", {9: False, 18: False, 25: False}, "heart"),
)
LASH_STYLES = ("Eyelashes", "Eyelashes Andromeda", "Eyelashes Bushy")


def paint_eye(pixels, shape):
    """Shapes the node group cannot draw. Pixels are rows from the bottom up."""
    size = pixels.shape[0]
    y, x = (np.mgrid[0:size, 0:size] + .5) / size
    if shape == "star":
        for cx, cy, radius in ((.68, .70, .24), (.32, .27, .13)):
            pixels[np.abs(x-cx)**.6 + np.abs(y-cy)**.6 <= radius**.6] = (1, 1, 1, 1)
    else:
        u, v = (x-.5)*3.2, (y-.48)*3.2
        pixels[(u*u + v*v - 1)**3 - u*u*v**3 <= 0] = (.75, .02, .12, 1)
        pixels[(x-.34)**2 + (y-.66)**2 <= .07**2] = (1, 1, 1, 1)


def bake_eye_styles(obj, mat, path, size=64):
    """Bake every eye style side by side, so the editor can switch by moving U.

    Returns the number of styles, or 0 when the material is not an Ice Cube eye.
    """
    tree = mat.node_tree if mat and mat.use_nodes else None
    group = next((n for n in tree.nodes if n.type == "GROUP" and n.node_tree
                  and n.node_tree.name.startswith("Ice Cube Eyes")), None) if tree else None
    if not group or len(group.inputs) <= 25:
        return 0
    tiles = []
    for _, settings, shape in EYE_STYLES:
        saved = {i: group.inputs[i].default_value for i in settings}
        try:
            for i, value in settings.items():
                group.inputs[i].default_value = value
            if not bake_material(obj, mat, path, size):
                return 0
        finally:
            for i, value in saved.items():
                group.inputs[i].default_value = value
        image = bpy.data.images.load(str(path.resolve()), check_existing=False)
        pixels = np.empty(size*size*4, dtype=np.float32)
        image.pixels.foreach_get(pixels)
        bpy.data.images.remove(image)
        pixels = pixels.reshape(size, size, 4)
        if shape:
            paint_eye(pixels, shape)
        tiles.append(pixels)
    atlas = bpy.data.images.new("MI eye styles", size*len(tiles), size, alpha=True)
    atlas.pixels.foreach_set(np.concatenate(tiles, axis=1).ravel())
    save_skin(atlas, path)
    bpy.data.images.remove(atlas)
    return len(tiles)


def bakes_from_shader(mat):
    """True for materials baked per mesh, whose result depends on its UV map."""
    tree = mat.node_tree if mat and mat.use_nodes else None
    return bool(tree) and any(n.type == "GROUP" and n.node_tree and n.node_tree.name.startswith("Ice Cube Eyes")
                              for n in tree.nodes)


def baked_pixels(obj, mat, size, kind, **settings):
    """Let Cycles bake a material over the UV map of a mesh. Returns the image, or None if it cannot."""
    tree, scene = mat.node_tree, bpy.context.scene
    if not obj.data.uv_layers or not hasattr(scene, "cycles") or not bpy.app.build_options.cycles:
        return None
    image = bpy.data.images.new("MI bake", size, size, alpha=True)
    target = tree.nodes.new("ShaderNodeTexImage")
    target.image = image
    previous = tree.nodes.active, scene.render.engine, scene.cycles.samples
    tree.nodes.active = target
    try:
        scene.render.engine = "CYCLES"
        scene.cycles.samples = 1
        copy = obj.copy()
        copy.data = obj.data.copy()
        copy.animation_data_clear()
        copy.modifiers.clear()
        copy.data.materials.clear()
        copy.data.materials.append(mat)
        scene.collection.objects.link(copy)
        try:
            with bpy.context.temp_override(active_object=copy, object=copy, selected_objects=[copy]):
                result = bpy.ops.object.bake(type=kind, margin=1, use_selected_to_active=False,
                                             target="IMAGE_TEXTURES", **settings)
                if "FINISHED" in result and any(image.pixels[:][3::4]):
                    return image
        finally:
            mesh = copy.data
            bpy.data.objects.remove(copy)
            bpy.data.meshes.remove(mesh)
    except (RuntimeError, TypeError):
        pass
    finally:
        tree.nodes.active, scene.render.engine, scene.cycles.samples = previous
        tree.nodes.remove(target)
    bpy.data.images.remove(image)
    return None


def bake_material(obj, mat, path, size=64):
    """Bake the base colour of a procedural material, such as the Ice Cube eyes.

    Its image node is only an optional input, so exporting that image alone
    loses the pupils and highlights. Returns False if Cycles cannot bake it.
    """
    image = baked_pixels(obj, mat, size, "DIFFUSE", pass_filter={"COLOR"}) if bakes_from_shader(mat) else None
    if not image:
        return False
    save_skin(image, path)
    bpy.data.images.remove(image)
    return True


def bake_blush(obj, mat, path, size=64):
    """Write the blush with the opacity it has at full strength, which the editor then lowers."""
    tree = mat.node_tree if mat and mat.use_nodes else None
    driven = {c.data_path.split('"')[1] for c in tree.animation_data.drivers if c.data_path.startswith("nodes[")
              and any(t.data_path.strip('[]"') == "blush_strength" for v in c.driver.variables for t in v.targets)
              } if tree and tree.animation_data else ()
    pattern = next((link.from_socket for name in driven for socket in tree.nodes[name].inputs for link in socket.links), None)
    output = next((n for n in tree.nodes if n.type == "OUTPUT_MATERIAL" and n.is_active_output), None) if pattern else None
    if not output:
        return False
    before = output.inputs["Surface"].links[0].from_socket if output.inputs["Surface"].links else None
    glow = tree.nodes.new("ShaderNodeEmission")
    tree.links.new(pattern, glow.inputs["Color"])
    tree.links.new(glow.outputs[0], output.inputs["Surface"])
    try:
        image = baked_pixels(obj, mat, size, "EMIT")
    finally:
        tree.nodes.remove(glow)
        if before:
            tree.links.new(before, output.inputs["Surface"])
    if not image:
        return False
    # The image holds display values, the pattern is linear
    amounts = np.clip(np.array(image.pixels[:]).reshape(-1, 4)[:, 0], 0, 1)
    amounts = np.where(amounts <= .04045, amounts / 12.92, ((amounts + .055) / 1.055) ** 2.4)
    color = [v * 12.92 if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055 for v in material_color(mat)[:3]]
    image.pixels[:] = np.c_[np.tile(color, (len(amounts), 1)), amounts].ravel().tolist()
    save_skin(image, path)
    bpy.data.images.remove(image)
    return True


def save_white_texture(path):
    image = bpy.data.images.new("MI untextured white", 1, 1, alpha=True, float_buffer=False)
    image.pixels[:] = (1, 1, 1, 1)
    save_skin(image, path)
    bpy.data.images.remove(image)


def reshaped(obj):
    """Fingers are trimmed by masks and cages, so their stored shape is wrong."""
    return "Fingers" in obj.name and any(m.type == "MASK" and m.show_viewport for m in obj.modifiers)


BODY_SHAPES = {"hip": ("Hip size", 2.0), "breast_size": ("Breast size", 1.5), "breast_angle": ("Breast angle", 1.5),
               "upper_body_width": ("Upper body width", 1.0), "lower_body_width": ("Lower body width", 1.0)}


def squish_keys(arm):
    """Shape keys that bulge the head and the body while they stretch, by their setting."""
    found = {}
    for shape_keys in bpy.data.shape_keys:
        for curve in shape_keys.animation_data.drivers if shape_keys.animation_data else ():
            for target in (t for v in curve.driver.variables for t in v.targets):
                for name in ("head_squish", "body_squish"):
                    if name in target.data_path and arm.get(name) and curve.data_path.startswith("key_blocks"):
                        found[name] = curve, shape_keys.key_blocks[curve.data_path.split('"')[1]]
    return found


def body_shapes(arm, objects):
    """Vertex offsets that the Ice Cube body lattices add for hips, breasts and widths.

    Body meshes are exported from their base vertices, so the lattice shape keys
    these settings drive are evaluated separately. Returns the offsets of the
    chosen settings per object, and for every setting how one unit more of it
    moves the vertices, all in armature space and editor pixels.
    """
    chosen = {key: float(arm[key]) for key in BODY_SHAPES if key in arm}
    objects = [o for o in objects if any(m.type == "LATTICE" and m.object for m in o.modifiers)]
    if not chosen or not objects:
        return {}, {}
    # Drivers stored as invalid in the file stay off until they are touched
    for shape_keys in bpy.data.shape_keys:
        for curve in shape_keys.animation_data.drivers if shape_keys.animation_data else ():
            targets = [t for v in curve.driver.variables for t in v.targets]
            if any(key in t.data_path for t in targets for key in chosen):
                for target in targets:
                    target.data_path = target.data_path
                curve.driver.type = curve.driver.type

    shown = [(m, m.show_viewport) for o in objects for m in o.modifiers]
    for modifier, visible in shown:
        modifier.show_viewport = visible and modifier.type == "LATTICE"

    def evaluate(**values):
        choose(arm, **{**chosen, **values})
        bpy.context.view_layer.update()
        graph = bpy.context.evaluated_depsgraph_get()
        result = {}
        for obj in objects:
            source = obj.evaluated_get(graph)
            mesh = source.to_mesh()
            relative = arm.matrix_world.inverted() @ source.matrix_world
            result[obj.name] = np.array([relative @ v.co for v in mesh.vertices]) * 16
            source.to_mesh_clear()
        return result

    def between(a, b, scale=1.0):
        moved = {name: (a[name] - b[name]) * scale for name in a if a[name].shape == b[name].shape}
        return {name: offsets for name, offsets in moved.items() if len(offsets) and np.abs(offsets).max() > 1e-4}

    shaped = evaluate()
    base = between(shaped, evaluate(**dict.fromkeys(chosen, 0.0)))
    changes = {}
    for key, value in chosen.items():
        other = BODY_SHAPES[key][1] if value < BODY_SHAPES[key][1] / 2 else 0.0
        changes[key] = between(evaluate(**{key: other}), shaped, 1 / (other - value))
    evaluate()
    squish = squish_keys(arm).get("body_squish")
    if squish:
        changes["body_squish"] = between(*squished(squish, evaluate))
    for modifier, visible in shown:
        modifier.show_viewport = visible
    bpy.context.view_layer.update()
    return base, {key: moved for key, moved in changes.items() if moved}


def squished(squish, evaluate):
    """Results of a function with the full and without the given shape key."""
    curve, key = squish
    curve.mute = True
    results = []
    for value in (1.0, 0.0):
        key.value = value
        key.id_data.update_tag()
        results.append(evaluate())
    curve.mute = False
    return results


FACE_SHAPES = {
    "head_taper": ("Head taper", 0, 1), "head_bulge": ("Head bulge", 0, 1),
    "eye_bulge": ("Eye bulge", 0, 1), "eye_depth": ("Eye depth", 0, 1),
    "eyebrow_height": ("Brow thickness", -1, 1),
    "eyebrow_taper": ("Brow taper", -1, 1),
    "mouth_depth": ("Mouth depth", -.65, 1),
    "inner_mouth_depth": ("Inner mouth depth", 0, 1), "bevel_mouth_strength": ("Mouth bevel", 0, 1),
    "teeth_curve": ("Teeth curve", 0, 1),
}
# Switchable settings that move vertices as well, with their range
SWITCHED_SHAPES = {"lipstick_thickness": (0, 2), "left_tear": (0, 1), "right_tear": (0, 1)}


def face_shapes(arm, face, channels):
    """Sample fixed-topology deformations. Several segments may share a single timeline."""
    base = face_positions(arm, face)
    result = {}
    limits = {key: item[1:] for key, item in FACE_SHAPES.items()}
    limits.update((key, ends) for key, ends in SWITCHED_SHAPES.items() if channels.find(key) >= 0)
    for key, (low, high) in limits.items():
        if key not in arm:
            continue
        original = arm[key]
        knots = [low, high]
        if key in ("eyebrow_taper", "mouth_depth", "teeth_curve"):
            knots = sorted(set([low, high, 0., .25, .5, .75, min(0., low / 2), float(original)]))
        segments = {}
        previous = None
        try:
            for i, value in enumerate(knots):
                if value == original:
                    current = base
                else:
                    choose(arm, **{key: value})
                    current = face_positions(arm, face)
                if any(current[n].shape != rest.shape for n, rest in base.items()):
                    segments.clear()
                    break
                if previous is not None:
                    slopes = {}
                    for name, rest in base.items():
                        delta = (current[name] - previous[name]) / (value - knots[i-1])
                        if len(rest) and abs(delta).max() > .0001:
                            slopes[name] = delta
                    if slopes:
                        segments[(key, knots[i-1], value)] = slopes
                previous = current
        finally:
            choose(arm, **{key: original})
            bpy.context.view_layer.update()
        result.update(segments)
    return result


def face_positions(arm, face):
    bpy.context.view_layer.update()
    graph = bpy.context.evaluated_depsgraph_get()
    result = {}
    for obj in face:
        source = obj.evaluated_get(graph)
        mesh = source.to_mesh()
        relative = arm.matrix_world.inverted() @ source.matrix_world
        result[obj.name] = np.array([relative @ v.co for v in mesh.vertices]).reshape(-1, 3) * 16
        source.to_mesh_clear()
    return result

def head_shapes(arm, face):
    """Vertex offsets that full head squish adds to the evaluated face meshes."""
    squish = squish_keys(arm).get("head_squish")
    if not squish:
        return {}

    full, none = squished(squish, lambda: face_positions(arm, face))
    return {name: full[name] - none[name] for name in full if full[name].shape == none[name].shape and len(full[name])}


def arm_shifts(arm, bone, types):
    """How far every arm type moves an arm sideways, and how far one unit of upper body width does."""
    def offset(width, **kind):
        choose(arm, upper_body_width=width, **kind)
        bpy.context.view_layer.update()
        pose, parent = arm.pose.bones[bone.name], arm.pose.bones[bone.parent.name]
        local = parent.matrix.inverted() @ pose.matrix
        rest = bone.parent.matrix_local.inverted() @ bone.matrix_local
        return bone.parent.matrix_local.to_3x3() @ (local.translation - rest.translation) * 16

    if "upper_body_width" not in arm or not bone.parent:
        return [[0., 0., 0.]], [0., 0., 0.]
    width, before = arm["upper_body_width"], arm.get("arm_type")
    arm.data.pose_position = "POSE"
    still = [offset(0.0, **({} if kind is None else dict(arm_type=kind))) for kind in types]
    kind = {} if before is None else dict(arm_type=before)
    wide = offset(1.0, **kind) - offset(0.0, **kind)
    offset(width, **kind)
    arm.data.pose_position = "REST"
    bpy.context.view_layer.update()
    return [list(shift) for shift in still], list(wide)


def record_folds(arm, chains, bones, name="fold"):
    """Record how the bones along a limb really sit while its elbow or knee bends.

    Curves and constraints round the joint in Blender. Every chain gets the
    hinge axis and, for some angles, the movement of its spline bones relative
    to the upper limb, in armature space and editor pixels.
    """
    limbs = []
    for chain in chains:
        prefix = bones[chain["upper"]].name[:-len(" Upper FK")]
        names = [prefix + " Upper Deform", prefix + " Lower Deform", prefix + " Lower FK", prefix + " Lower IK"]
        key = prefix.lower().replace(" ", "_") + "_ik"
        if any(n not in arm.pose.bones for n in names) or key not in arm:
            continue
        solver = arm.pose.bones[names[3]]
        axes = [k for k in range(3) if getattr(solver, "use_ik_limit_" + "xyz"[k])]
        if len(axes) == 1:
            limbs.append((chain, names, key, axes[0]))
    if not limbs:
        return
    saved = [(p, p.matrix_basis.copy()) for p in arm.pose.bones]
    for pose, _ in saved:
        pose.matrix_basis = Matrix.Identity(4)
    modes = {key: arm[key] for _, _, key, _ in limbs}
    arm.data.pose_position = "POSE"
    for key in modes:
        arm[key] = type(modes[key])(0)
    angles, fixes = list(range(-130, 131, 10)), {}
    for chain, names, _, axis in limbs:
        direction = bones[chain["lower"]].matrix_local.to_3x3().col[axis]
        chain[name] = dict(axis=list(direction), angles=angles, places=[], fixes=[])
        spline = {bones[i].name for i in chain["spline"]}
        fixes[id(chain)] = next((found[0].data for found in (bend_fix(o) for o in bpy.data.objects if o.type == "LATTICE"
                                 and any(g.name in spline for g in o.vertex_groups)) if found), None)
    for angle in angles:
        for _, names, _, axis in limbs:
            arm.pose.bones[names[2]].matrix_basis = Matrix.Rotation(math.radians(angle), 4, "XYZ"[axis])
        arm.update_tag()
        bpy.context.view_layer.update()
        graph = bpy.context.evaluated_depsgraph_get()
        for chain, names, _, _ in limbs:
            upper = arm.pose.bones[names[0]]
            frame = (upper.matrix @ upper.bone.matrix_local.inverted()).inverted()
            row = []
            for i in chain["spline"]:
                place = frame @ arm.pose.bones[bones[i].name].matrix @ bones[i].matrix_local.inverted()
                row += [round(place[r][c] * (16 if c == 3 else 1), 5) + 0. for r in range(3) for c in range(4)]
            chain[name]["places"].append(row)
            fix = fixes[id(chain)]
            value = fix.evaluated_get(graph).shape_keys.key_blocks[1].value if fix else 0
            chain[name]["fixes"].append(round(value, 5))
    for key, value in modes.items():
        arm[key] = value
    for pose, matrix in saved:
        pose.matrix_basis = matrix
    arm.data.pose_position = "REST"
    arm.update_tag()
    bpy.context.view_layer.update()


def mesh_data(obj, arm, indices, stream, keep_materials, textures, used, material_groups=None, evaluated=False, grids=(), first_corner=0, box=None, projection=None, body_offsets=None, changes=(), anchors=None, torso=-1, faces_when=None):
    # Face meshes get their real shape from modifiers, shape keys and lattices,
    # so read them after evaluation. The armature is in rest position.
    final = evaluated or (arm.get("face_rig") and reshaped(obj))
    source = obj.evaluated_get(bpy.context.evaluated_depsgraph_get()) if final else None
    mesh = source.to_mesh() if final else obj.data
    mesh.calc_loop_triangles()
    triangles, ranges = list(mesh.loop_triangles), []
    if faces_when and len(faces_when) == len(mesh.polygons):
        # Faces that come and go together are stored next to each other
        triangles.sort(key=lambda t: faces_when[t.polygon_index])
        corner = first_corner
        for when, group in itertools.groupby(triangles, key=lambda t: faces_when[t.polygon_index]):
            end = corner + 3 * len(list(group))
            ranges.append([corner, end, [list(condition) for condition in when]])
            corner = end
    if hasattr(mesh, "calc_normals_split"):
        mesh.calc_normals_split()
    relative = arm.matrix_world.inverted() @ obj.matrix_world
    if evaluated and projection is not None:
        planes, owner = skin_projection(obj, mesh, relative)
        if planes:
            corner = first_corner
            for triangle in triangles:
                for loop in triangle.loops:
                    if owner[loop] >= 0:
                        projection["corners"].append(corner)
                        projection["ids"].append(len(projection["planes"]) + owner[loop])
                    corner += 1
            projection["planes"].extend(planes)
    normals = relative.to_3x3().inverted().transposed()
    baked = shader_uvs(mesh) if evaluated else []
    groups = {g.index: indices[g.name] for g in obj.vertex_groups if g.name in indices}
    uv = mesh.uv_layers.active
    materials = []
    for slot in (obj.material_slots if keep_materials else []):
        mat = slot.material
        images = [bpy.path.abspath(n.image.filepath) for n in mat.node_tree.nodes
                  if n.type == "TEX_IMAGE" and n.image] if textures and mat and mat.use_nodes else []
        materials.append(dict(name=slot.name, images=images,
                              group=(material_groups or {}).get((obj.name, len(materials)), 0)))
    samples = [] if evaluated else [cage_sampler(lat, arm, indices, torso) for lat in cages(obj, arm)]
    rigid = face_rigid_bone(obj, arm, indices, evaluated)
    cache, held_by = {}, {}
    for vertex in mesh.vertices:
        weights = [(groups[g.group],g.weight) for g in vertex.groups if g.group in groups and g.weight>0]
        if not weights and rigid is not None:
            weights = [(rigid,1)]
        place = relative @ vertex.co
        if body_offsets is not None and not final and len(body_offsets) == len(mesh.vertices):
            place = place + Vector(body_offsets[vertex.index]) / 16
        for sample in samples:
            if not weights:
                found = sample(place)
                weights = [(bone, weight) for bone, weight, _, _ in found]
                total = sum(w for _, w in weights)
                if found and anchors is not None:
                    held = [[(a - place) * 16, b * 16] for _, _, a, b in found]
                    rest = -sum((w / total * a for (_, w), (a, _) in zip(weights, held)), Vector((0, 0, 0)))
                    held_by[vertex.index] = len(anchors["places"])
                    anchors["bones"].append([bone for bone, _ in weights])
                    anchors["rests"].append([round(v, 5) + 0. for v in rest])
                    anchors["places"].append([round(v, 5) + 0. for a, b in held for v in (*a, *b)])
        cache[vertex.index] = weights
    for index, weights in enumerate((evaluated and blended_weights(obj, indices, len(mesh.vertices))) or []):
        if weights:
            cache[index] = weights
    faces = []
    # Pack each loop once. Most of the subdivided head never moves, and a
    # single loop can appear in several triangles and in multiple controls.
    active = []
    mouth = {g.index for g in obj.vertex_groups if any(part in g.name for part in MOUTH_PARTS)}
    for name, grid, shapes in grids:
        if obj not in shapes:
            continue
        offsets, uvs = shapes[obj]
        if offsets.shape[1] != len(mesh.vertices) or uvs.shape[1] not in (0, len(mesh.loops)):
            continue
        indices_by_loop = np.empty(len(mesh.loops), dtype=np.int32)
        mesh.loops.foreach_get("vertex_index", indices_by_loop)
        values = np.zeros((len(mesh.loops), len(offsets), 5))
        values[:, :, :3] = offsets[:, indices_by_loop].transpose(1, 0, 2)
        if grid.get("residual"):
            # Skinning already moves these points with the control's bones.
            # Record what is left over after the armature and subdivision.
            bone = arm.data.bones[name]
            family = {indices[b.name] for b in (bone, *bone.children_recursive) if b.name in indices}
            share = np.array([sum(w for i, w in cache[v.index] if i in family) /
                              (sum(w for _, w in cache[v.index]) or 1) for v in mesh.vertices])
            axes = np.array(bone.matrix_local.to_3x3())
            moved = np.array([axes @ (x, y, 0) for y in grid["y"] for x in grid["x"]])
            values[:, :, :3] -= share[indices_by_loop, None, None] * moved[None, :, :]
        if uvs.shape[1] and uvs.shape[2] and obj.name != "Tongue":
            values[:, :, 3:] = uvs.transpose(1, 0, 2) * (1, -1)
        # Thousandths of a pixel, but finer texture coordinates
        values[:, :, :3] = np.rint(values[:, :, :3] * 1000) * 10
        values = np.rint(np.where(np.isin(np.arange(5), (3, 4)), values * 10000, values)).astype(np.int32)
        moving = (np.abs(values) > 20).any(axis=(1, 2))
        if grid.get("main"):
            # Keep neutral vertices whose weights must still follow the head
            attached = np.array([any(g.group in mouth and g.weight > 0 for g in v.groups)
                                 for v in mesh.vertices], dtype=bool)
            moving |= attached[indices_by_loop]
        slots, loop_slots = {}, {}
        for loop_index in np.flatnonzero(moving):
            samples = values[loop_index]
            side = int((relative @ mesh.vertices[indices_by_loop[loop_index]].co).x < 0) if grid["blinks"] else 0
            key = samples.tobytes(), side
            if key not in slots:
                slots[key] = len(grid["shapes"][0]) // 5
                if grid["blinks"]:
                    grid["sides"].append(side)
                for target, row in zip(grid["shapes"], (samples / 10000).tolist()):
                    target.extend(row)
            loop_slots[int(loop_index)] = slots[key]
        if loop_slots:
            active.append((grid, loop_slots))

    for tri in triangles:
        faces.append(tri.material_index)
        material_group = material_groups.get((obj.name, tri.material_index), 0) if material_groups else 0
        for i in tri.loops:
            loop = mesh.loops[i]
            vertex = mesh.vertices[loop.vertex_index]
            pos = clamped(relative @ vertex.co, box) * 16
            if body_offsets is not None and not final and len(body_offsets) == len(mesh.vertices):
                pos = pos + Vector(body_offsets[vertex.index])
            for shape, offsets in changes:
                if len(offsets) != len(mesh.vertices):
                    continue
                offset = tuple(round(float(v), 3) + 0. for v in offsets[vertex.index])
                if any(offset):
                    slot = shape["known"].setdefault(offset, len(shape["known"]))
                    shape["corners"].append(first_corner)
                    shape["slots"].append(slot)
            normal = (normals @ loop.normal).normalized()
            u, v = baked[i] if len(baked) else uv.data[i].uv if uv else (0, 0)
            weights = cache[vertex.index]
            total = sum(w for _, w in weights)
            if vertex.index in held_by:
                anchors["corners"].append(first_corner)
                anchors["slots"].append(held_by[vertex.index])
            for morph, loop_slots in active:
                slot = loop_slots.get(i)
                if slot is not None:
                    morph["bones"].update(bone for bone, _ in weights)
                    morph["corners"].append(first_corner)
                    morph["slots"].append(slot)
            first_corner += 1
            stream.write(struct.pack("<8fII", *pos, *normal, u, 1-v, material_group, len(weights)))
            for bone, weight in weights:
                used.add(bone)
                stream.write(struct.pack("<If", bone, weight/total))
    if final:
        source.to_mesh_clear()
    return dict(name=obj.name, transform=flat(convert(relative)), materials=materials,
                triangles=len(faces), material_indices=faces), ranges


def wire_control(pose):
    """Store the controller mesh as pairs of bone-local endpoints."""
    shape = pose.custom_shape
    if not shape or shape.type != "MESH":
        return []
    return wire_points(pose, shape.data) if len(shape.data.edges) <= 1024 else []


def wire_points(pose, mesh):
    size = pose.bone.length if pose.use_custom_shape_bone_size else 1
    matrix = Matrix.LocRotScale(pose.custom_shape_translation * size,
                                pose.custom_shape_rotation_euler,
                                pose.custom_shape_scale_xyz * size)
    if pose.custom_shape_transform:
        matrix = pose.bone.matrix_local.inverted() @ pose.custom_shape_transform.bone.matrix_local @ matrix
    points = [tuple(round(v*16,5) for v in matrix @ vert.co) for vert in mesh.vertices]
    edges = mesh.edges
    if len(edges) > 1024:
        # The editor draws up to 1024 segments, the longest show the shape best
        length = lambda edge: (mesh.vertices[edge.vertices[0]].co - mesh.vertices[edge.vertices[1]].co).length
        edges = sorted(edges, key=length, reverse=True)[:1024]
    return [v for edge in edges for i in edge.vertices for v in points[i]]


def face_rigid_bone(obj, arm, indices, is_face=False):
    """Return the fallback deform bone for detached Ice Cube face meshes."""
    if obj.parent == arm and obj.parent_type == "BONE" and obj.parent_bone in indices:
        return indices[obj.parent_bone]
    if obj.name == "Head" or is_face:
        return indices.get("Head")
    return None


def control_profile(arm, bones, tracks, used, has_face=False, fingers=()):
    index = {b.name:i for i,b in enumerate(bones)}
    chains = []
    visible = set()
    facial = []
    finger_controls = {m["source"] for joints in fingers for joint in joints for m in joint["maps"]
                       if arm.get(bones[m["source"]].name.split()[0].lower() + "_fingers")}
    panel = has_face and all(n in index for n in PANEL + BANDS)
    # Recognize the Ice Cube constraint layout, independent of object names.
    # Other armatures retain their original vertex groups and rest transforms.
    for p in arm.pose.bones:
        if not p.name.endswith(" Upper Deform"):
            continue
        prefix = p.name[:-len(" Upper Deform")]
        key = prefix.lower().replace(" ", "_") + "_ik"
        if key not in arm:
            continue
        names = [prefix + suffix for suffix in (" Upper FK"," Lower FK"," IK"," IK Pole")]
        names.append(next((prefix+s for s in (" Wrist Control"," Ankle Control") if prefix+s in index), ""))
        names.append(prefix+" Twist")
        if not all(n in index for n in names) or "Root" not in index:
            continue
        upper, lower, target, pole, end, twist = [index[n] for n in names]
        if not bones[upper].parent or bones[lower].parent != bones[upper]:
            continue
        spline = [i for i,b in enumerate(bones) if i in used and
                  (b.name == prefix+" Spline" or b.name.startswith(prefix+" Spline."))]
        if not spline:
            continue
        base = index[bones[upper].parent.name]
        roll = index.get(prefix+" Footroll", -1)
        tracks[target]["rig_solver"] = 0
        tracks[target]["rig_ik_default"] = bool(arm[key])
        tracks[target]["rig_stretch"] = bool(arm.get(key.replace("_ik", "_stretch"), any(
            c.type == "IK" and c.use_stretch for p in arm.pose.bones
            if p.name.startswith(prefix) for c in p.constraints)))
        tracks[target]["rig_mode_target"] = tracks[target]["id"]
        tracks[target]["rig_mode_role"] = 3
        for i, role in ((upper, 2), (lower, 2), (pole, 1), (roll, 1)):
            if i < 0:
                continue
            tracks[i]["rig_mode_target"] = tracks[target]["id"]
            tracks[i]["rig_mode_role"] = role
        hand = [i for i,b in enumerate(bones) if prefix.endswith("Arm") and any(p.name == prefix+" Tweak 6" for p in b.parent_recursive)]
        # Closest reach comes from the rig's elbow or knee limit
        bend = math.pi
        solver = arm.pose.bones.get(prefix+" Lower IK")
        for axis in "xyz" if solver else "":
            if getattr(solver, "use_ik_limit_"+axis):
                bend = max(abs(getattr(solver, "ik_min_"+axis)), abs(getattr(solver, "ik_max_"+axis)))
        # Unlocked wrists keep following the forearm while IK is on
        lock = key.replace("_ik", "_wrist_lock" if "arm" in key else "_ankle_lock")
        chains.append(dict(lock=bool(arm.get(lock, 1)), bend=bend, tip=index.get(prefix+" Tweak 6",-1), upper=upper, lower=lower, target=target, pole=pole,
                           pole_parent=index.get(bones[pole].parent.name,-1) if bones[pole].parent else -1, end=end,
                           twist=twist, base=base, root=index["Root"], roll=roll,
                           stretch=bool(arm.get(key.replace("_ik", "_stretch"), any(
                               c.type == "IK" and c.use_stretch for p in arm.pose.bones
                               if p.name.startswith(prefix) for c in p.constraints))),
                           ik=bool(arm[key]), spline=spline, hand=hand))
        visible.update([upper,lower,end,twist])
        # Export both mode controllers even when this limb starts in FK.
        # Visibility flags hide the inactive mode, but its wires must exist so
        # switching to IK can actually reveal the target and pole.
        visible.update([target,pole,roll])
    for i,b in enumerate(bones):
        pose = arm.pose.bones[b.name]
        show = not b.hide and (not b.collections or any(c.is_visible_effectively for c in b.collections))
        if chains:
            face = has_face and (b.name in {"Mouth", "Mouth Upper", "Mouth Lower", "Mouth Left", "Mouth Right",
                    "Eyes", "Eye Widen", "Eye Widen Left", "Eye Widen Right", "Eye Position", "Eyebrow Pos", "Eyebrows", "Eyelid Upper Control", "Eyelid Lower Control"}
                    or b.name in {side+part for side in ("Left ", "Right ") for part in ("Eye", "Iris", "Eyebrow", "Eyebrow Bend")}
                    or b.name in LID_CONTROLS)
            face = face or (has_face and any(b.name == side + " Mouth " + part + " " + str(n)
                                      for side in ("Left", "Right") for part in ("Upper", "Lower") for n in range(1,4)))
            face = face or (panel and b.name in PANEL)
            if face:
                facial.append(i)
            show = face or i in finger_controls or i in visible or b.name in {"Head","Root","Body","Body Top Bend","Waist",
                                              "Hip","Left Shoulder","Right Shoulder","Head Squish"}
        if show:
            points = wire_control(pose)
            if points:
                tracks[i]["rig_wire"] = points
                if chains:
                    # 1 move, 2 rotate. Add 2 for secondary handles.
                    rotate = not face and b.name.endswith((" FK", " Twist", " Control", " Footroll", " Shoulder")) or b.name in {"Head","Waist","Hip"}
                    detail = (i in finger_controls and not b.name.endswith("Fingers Main")) or b.name.endswith((" Twist"," Footroll"," Shoulder"," Wrist Control"," Ankle Control")) or b.name in {
                        "Eye Widen","Eye Widen Left","Eye Widen Right","Head Squish","Waist","Teeth Upper M","Teeth Lower M","Tongue Bendy Tail",
                        "Left Eye","Right Eye","Mouth Upper","Mouth Lower","Mouth Left","Mouth Right"} or (
                        b.name in LID_CONTROLS and b.name.endswith((" 1"," 3")))
                    tracks[i]["rig_tool"] = (2 if rotate and b.name != "Mouth Control" else 1) + 2*detail
                tracks[i]["rig_color"] = handle_color(pose)
        if chains or used:
            tracks[i]["rig_control"] = not ("rig_wire" in tracks[i] or (not chains and i in used))
        if chains and tracks[i]["rig_control"] and b.name != "root_scale":
            tracks[i]["rig_helper"] = True
    drivers = {}
    mouth_segments = []
    facial_mappings = []
    if panel and chains:
        drivers = {bones[i].name:i for i in facial}
        for name in BANDS:
            drivers[name] = index[name]
            facial.append(index[name])
        for side in ("Left", "Right"):
            round_index = index["Round Mouth " + side]
            for part in ("Upper", "Lower"):
                for number in range(1,4):
                    name = f"{side} Mouth {part} {number}"
                    pose = arm.pose.bones.get(name)
                    if not pose:
                        continue
                    # The round control drives the influence of one of several similar constraints
                    rounding = {c.name for c in pose.constraints if any(
                        curve.data_path == f'pose.bones["{name}"].constraints["{c.name}"].influence'
                        and any(t.bone_target.startswith("Round Mouth") for v in curve.driver.variables for t in v.targets)
                        for curve in (arm.animation_data.drivers if arm.animation_data else []))}
                    for constraint in pose.constraints:
                        if rounding and constraint.name not in rounding:
                            continue
                        if (constraint.type != "TRANSFORM" or constraint.target != arm or
                                constraint.subtarget != "Mouth Control" or constraint.map_from != "LOCATION" or
                                constraint.map_to != "LOCATION"):
                            continue
                        segment = dict(bone=index[name], round=round_index,
                            source_min=[0.0, 0.0], source_max=[0.0, 0.0],
                            target_min=[0.0, 0.0], target_max=[0.0, 0.0])
                        mapped = False
                        for axis, channel in enumerate("xy"):
                            lo = getattr(constraint, "from_min_" + channel)
                            hi = getattr(constraint, "from_max_" + channel)
                            if abs(hi - lo) < 1e-6 or getattr(constraint, "map_to_" + channel + "_from") != channel.upper():
                                continue
                            segment["source_min"][axis] = lo
                            segment["source_max"][axis] = hi
                            segment["target_min"][axis] = getattr(constraint, "to_min_" + channel)
                            segment["target_max"][axis] = getattr(constraint, "to_max_" + channel)
                            mapped = True
                        if mapped:
                            mouth_segments.append(segment)
                        break
        # Eyelid shape controls; Eye Widen L/R copy the scale of the shared Eye Widen
        widen = {"Eye Widen Left", "Eye Widen Right"}
        for name in widen | {"Eyelid Upper Control", "Eyelid Lower Control", "Eye Widen", "Eyes"}:
            if name in index:
                drivers[name] = index[name]
                if index[name] not in facial:
                    facial.append(index[name])
        facial_sources = widen | {"Left Eye Blink", "Right Eye Blink", "Eyelid Upper Control",
                          "Eyelid Lower Control", "Mouth Control", "Mouth Left", "Mouth Right", "Eyebrows", "Eyes"}
        # The shared Eyes control moves both irises with a Copy Location
        for pose in arm.pose.bones:
            for constraint in pose.constraints:
                if (constraint.type != "COPY_LOCATION" or constraint.target != arm or
                        constraint.subtarget != "Eyes" or "Eyes" not in drivers or constraint.influence <= 0):
                    continue
                source_index = drivers["Eyes"]
                for axis, channel in enumerate("xyz"):
                    if getattr(constraint, "use_" + channel):
                        sign = -1.0 if getattr(constraint, "invert_" + channel) else 1.0
                        facial_mappings.append(dict(bone=index[pose.name], source=source_index,
                            parent=index.get(bones[source_index].parent.name, -1), input_type=0,
                            input_axis=axis, output_axis=axis, source_min=0.0, source_max=1.0,
                            target_min=0.0, target_max=sign*constraint.influence, extrapolate=True))
        # The skin above the lids follows each eye halfway
        for pose in arm.pose.bones:
            for constraint in pose.constraints:
                source = constraint.subtarget if constraint.type == "COPY_LOCATION" and constraint.target == arm else ""
                if source in {"Left Eye", "Right Eye"} and source in drivers and constraint.use_offset and constraint.influence > 0:
                    for axis, channel in enumerate("xyz"):
                        if getattr(constraint, "use_" + channel):
                            sign = -1.0 if getattr(constraint, "invert_" + channel) else 1.0
                            facial_mappings.append(dict(bone=index[pose.name], source=drivers[source],
                                parent=index.get(bones[drivers[source]].parent.name, -1), input_type=0,
                                input_axis=axis, output_axis=axis, source_min=0.0, source_max=1.0,
                                target_min=0.0, target_max=sign*constraint.influence, extrapolate=True))
        # Scaling the Eyes control resizes both pupils
        for pose in arm.pose.bones:
            for constraint in pose.constraints:
                if (constraint.type == "COPY_SCALE" and constraint.target == arm and constraint.subtarget == "Eyes" and
                        "Eyes" in drivers and constraint.influence > 0 and not constraint.mute):
                    source_index = drivers["Eyes"]
                    for axis, channel in enumerate("xyz"):
                        if getattr(constraint, "use_" + channel):
                            facial_mappings.append(dict(bone=index[pose.name], source=source_index,
                                parent=index.get(bones[source_index].parent.name, -1), input_type=2, scale=True,
                                input_axis=axis, output_axis=axis, source_min=0.0, source_max=1.0,
                                target_min=1.0-constraint.influence, target_max=1.0, extrapolate=True))
        for pose in arm.pose.bones:
            target_index = index[pose.name]
            for constraint in pose.constraints:
                if (constraint.type != "TRANSFORM" or constraint.target != arm or
                        constraint.subtarget not in facial_sources or constraint.subtarget not in drivers or
                        constraint.map_from not in {"LOCATION", "ROTATION", "SCALE"} or
                        constraint.map_to != "LOCATION" or constraint.influence <= 0):
                    continue
                # Only the eyelids are shaped by rotating or scaling a control
                kind = ("LOCATION", "ROTATION", "SCALE").index(constraint.map_from)
                if kind and not (constraint.subtarget in widen or constraint.subtarget == "Eyes" or
                                 constraint.subtarget.startswith("Eyelid ")):
                    continue
                suffix = ("", "_rot", "_scale")[kind]
                # The six mouth-segment bones on each side are serialized in
                # mouth_segments with their round-control blend. Do not also
                # apply the same Mouth Control constraints as generic mappings.
                if constraint.subtarget == "Mouth Control" and pose.name.startswith(("Left Mouth ", "Right Mouth ")):
                    continue
                sources = [constraint.subtarget]
                if constraint.subtarget in widen and "Eye Widen" in drivers:
                    sources.append("Eye Widen")
                for source_name in sources:
                    source_index = drivers[source_name]
                    source_parent = index.get(bones[source_index].parent.name, -1) if bones[source_index].parent else -1
                    for output_axis, channel in enumerate("xyz"):
                        source_channel = getattr(constraint, "map_to_" + channel + "_from").lower()
                        if source_channel not in "xyz":
                            continue
                        input_axis = "xyz".index(source_channel)
                        lo = getattr(constraint, "from_min_" + source_channel + suffix)
                        hi = getattr(constraint, "from_max_" + source_channel + suffix)
                        out_lo = getattr(constraint, "to_min_" + channel)
                        out_hi = getattr(constraint, "to_max_" + channel)
                        if abs(hi - lo) < 1e-6 or abs(out_hi - out_lo) < 1e-6:
                            continue
                        facial_mappings.append(dict(bone=target_index, source=source_index, parent=source_parent,
                            input_type=kind, input_axis=input_axis, output_axis=output_axis, source_min=lo, source_max=hi,
                            target_min=out_lo, target_max=out_hi,
                            extrapolate=constraint.use_motion_extrapolate))
    face_bones = []
    head_index = index.get("Head", -1)
    if has_face and head_index >= 0:
        for i, bone in enumerate(bones):
            parent = bone.parent
            while parent and parent.name != "Head":
                parent = parent.parent
            if parent and i != head_index and bone.use_deform:
                face_bones.append(i)
    # Lids lose what moves them on their own while a blink closes them
    for curve in arm.animation_data.drivers if arm.animation_data and facial_mappings else []:
        blink = next((t.bone_target for v in curve.driver.variables for t in v.targets
                      if t.bone_target.endswith(" Eye Blink")), None)
        if blink in index and bones[index[blink]].parent and ".constraints[" in curve.data_path and curve.data_path.endswith(".influence"):
            bone, constraint = curve.data_path.split('"')[1::2][:2]
            if bone in index and arm.pose.bones[bone].constraints[constraint].type == "COPY_TRANSFORMS":
                for mapping in facial_mappings:
                    if mapping["bone"] == index[bone]:
                        mapping["blink"] = [index[blink], index[bones[index[blink]].parent.name]]
    # The lower teeth follow the lower lip until they meet the upper ones
    teeth = {}

    def automatic(name):
        # Vertical motion that the mouth control gives a bone by itself
        return [[v*16 for v in (c.from_min_y, c.from_max_y, c.to_min_y, c.to_max_y)] for c in arm.pose.bones[name].constraints
                if c.type == "TRANSFORM" and c.subtarget == "Mouth Control" and c.map_from == c.map_to == "LOCATION"
                and c.map_to_y_from == "Y" and c.influence > 0 and abs(c.from_max_y-c.from_min_y) > 1e-6]
    lower = arm.pose.bones.get("Teeth Lower M")
    for constraint in lower.constraints if lower and drivers else []:
        if constraint.type == "COPY_LOCATION" and constraint.subtarget == "Mouth Lower" and constraint.use_y and constraint.use_offset:
            if any(c.type == "FLOOR" and c.subtarget == "Teeth Upper M" for c in lower.constraints):
                teeth = dict(follow=constraint.influence, lip=automatic("Mouth Lower"), upper=automatic("Teeth Upper M"))
    return dict(chains=chains, face=face_bones, drivers=drivers, mouth_segments=mouth_segments, teeth=teeth,
                facial_mappings=facial_mappings,
                spine_ease=bendy_ease(arm),
                head=index.get("Head",-1), squish=index.get("Head Squish",-1),
                chest=index.get("Body Top Bend",-1), torso=index.get("Body Bendy",-1))



def handle_conditions(arm, channels, bones, tracks):
    """Handles that the rig only shows with some of its settings."""
    def visible():
        bpy.context.view_layer.update()
        return {b.name for b in arm.data.bones
                if not b.hide and (not b.collections or any(c.is_visible_effectively for c in b.collections))}

    full, found = visible(), {}
    for key, other in (("left_fingers", 0), ("right_fingers", 0), ("tongue", 0), ("cartoon_mouth", 1), ("arm_type", 2)):
        if channels.find(key) < 0:
            continue
        before = arm[key]
        choose(arm, **{key: other})
        for name in full - visible():
            found.setdefault(name, []).append(channels.condition(key, set(range(len(SETTINGS[key][4]) or 2)) - {other}))
        choose(arm, **{key: before})
    bpy.context.view_layer.update()
    return [dict(bone=i, when=found[b.name]) for i, b in enumerate(bones) if b.name in found and "rig_wire" in tracks[i]]


def bendy_ease(arm):
    """Strength of the torso curve at both ends, the handles of its bendy bone."""
    pose = arm.pose.bones.get("Body Bendy")
    return [pose.bone.bbone_easein + pose.bbone_easein, pose.bone.bbone_easeout + pose.bbone_easeout] if pose else []


def live_bones(tracks, parents, used, profile, grids):
    """Bones that still matter once the controls have been exported.

    Ice Cube reaches most of its bones through Blender constraints, which are
    exported as controls instead. Bones that neither deform the mesh, draw a
    handle nor feed a control would only slow the timeline down. Mappings and
    constraints that end in such bones are dropped from the profile.
    """
    visible = {i for i, track in enumerate(tracks) if not track.get("rig_helper")}
    live = visible | used | set(profile["drivers"].values())
    live.update(profile[key] for key in ("head", "squish", "chest", "torso"))
    for chain in profile["chains"]:
        live.update(chain[key] for key in ("upper", "lower", "target", "pole", "end", "twist", "base", "root", "roll", "tip"))
        live.update(chain["spline"])
    for segment in profile["mouth_segments"]:
        live.update((segment["bone"], segment["round"]))
    for style in profile.get("styles", {}).values():
        live.update((style["control"], style["parent"]))
    sampled = set()
    for grid in grids:
        live.update((grid["control"], grid["parent"], grid["head"]))
        live.update(bone for blink in grid["blinks"] for bone in blink)
        if not grid["uv_only"]:
            sampled.add(grid["control"])
    # A recorded shape replaces the movement mappings of its control
    blinks = {profile["drivers"].get(side + " Eye Blink") for side in ("Left", "Right")} - sampled
    profile["facial_mappings"] = [m for m in profile["facial_mappings"]
        if m["source"] in blinks or (m["bone"] in live and (m["input_type"] or m["source"] not in sampled))]
    for mapping in profile["facial_mappings"]:
        live.update((mapping["bone"], mapping["source"], mapping["parent"], *mapping.get("blink", ())))

    def with_parents():
        found = set()
        for bone in live:
            while bone >= 0 and bone not in found:
                found.add(bone)
                bone = parents[bone]
        return found

    # Posing a bone moves its children, so a constraint matters to all of them
    kept = with_parents()
    while True:
        for joint in itertools.chain(*profile.get("constraints", [])):
            if joint["bone"] in kept:
                live.update(m["source"] for m in joint["maps"])
        grown = with_parents()
        if grown == kept:
            break
        kept = grown
    if "constraints" in profile:
        profile["constraints"] = [[joint for joint in joints if joint["bone"] in kept] for joints in profile["constraints"]]
    for chain in profile["chains"]:
        chain["hand"] = [i for i in chain["hand"] if i in kept]
    profile["face"] = [i for i in profile["face"] if i in kept]
    return sorted(kept)


def renumber_controls(profile, grids, order):
    """Point every bone index in the exported controls at its new position."""
    def moved(value):
        return [moved(v) for v in value] if isinstance(value, list) else order.get(value, -1)

    def change(items, *keys):
        for item in items:
            for key in keys:
                if key in item:
                    item[key] = moved(item[key])

    change([profile], "face", "head", "squish", "chest", "torso")
    change(profile["chains"], "upper", "lower", "target", "pole", "pole_parent", "end", "twist", "base",
           "root", "roll", "tip", "spline", "hand")
    change(profile["mouth_segments"], "bone", "round")
    change(profile["facial_mappings"], "bone", "source", "parent", "blink")
    for joint in itertools.chain(*profile.get("constraints", [])):
        change([joint], "bone")
        change(joint["maps"], "source")
    change(profile.get("handles_when", []), "bone")
    change(profile.get("styles", {}).values(), "control", "parent")
    change(grids, "control", "parent", "head")
    for grid in grids:
        grid["blinks"] = moved(grid["blinks"])
        change(grid["handles"], "bone")
        grid["handles"] = [handle for handle in grid["handles"] if handle["bone"] >= 0]
        grid["bones"] = {order[i] for i in grid["bones"]}
    profile["drivers"] = {name: order[i] for name, i in profile["drivers"].items()}


def renumber_corners(data, order):
    """Rewrite the bone indices of the packed mesh corners."""
    data = bytearray(data)
    offset = 0
    while offset < len(data):
        count = struct.unpack_from("<I", data, offset + 36)[0]
        offset += 40
        for _ in range(count):
            struct.pack_into("<I", data, offset, order[struct.unpack_from("<I", data, offset)[0]])
            offset += 8
    return data


def bone_template(template, name):
    return dict(id=template, type="cube", name=name, shape=dict(
        tex="null", tex_material="null", tex_normal="null", closed=True,
        tex_hrepeat=1, tex_vrepeat=1, detail=32))


def blended_weights(obj, indices, count):
    """Weights of a mesh that is subdivided after its armature, or None.

    Subdivision smooths the posed points, but only spreads weights evenly. The
    weights that lead to the same points are found by smoothing them instead.
    """
    # A probe updates the depsgraph, invalidating references to evaluated modifiers.
    shown = [(m.name, m.type) for m in obj.evaluated_get(bpy.context.evaluated_depsgraph_get()).modifiers
             if m.show_viewport]
    kinds = [kind for _, kind in shown]
    if "ARMATURE" not in kinds or "SUBSURF" not in kinds[kinds.index("ARMATURE"):]:
        return None
    first = kinds.index("ARMATURE")
    groups = {g.index: indices[g.name] for g in obj.vertex_groups if g.name in indices}
    if not groups:
        return None
    bones = sorted(set(groups.values()))
    columns = {group: i for i, group in enumerate(bones)}
    probe = BlenderMesh.Probe(obj)
    try:
        probe.enable([name for name, _ in shown[:first]])
        mesh = probe.mesh()
    finally:
        probe.remove()
    weights = np.zeros((len(mesh.vertices), -(-len(bones) // 3) * 3))
    for vertex in mesh.vertices:
        for g in vertex.groups:
            if g.group in groups:
                weights[vertex.index, columns[groups[g.group]]] += g.weight
    total = weights.sum(axis=1, keepdims=True)
    weights /= np.where(total > 0, total, 1)
    smooth = BlenderMesh.Probe(obj, mesh)
    try:
        smooth.enable([name for name, kind in shown[first+1:] if kind == "SUBSURF"])
        found = np.hstack([smooth.points(weights[:, k:k+3]) for k in range(0, weights.shape[1], 3)])
    finally:
        smooth.remove()
    if len(found) != count:
        return None
    return [[(bones[k], float(row[k])) for k in np.flatnonzero(row > 1e-4)] for row in found]


def is_ice_cube(arm):
    """Ice Cube rigs have their own exporter and controls in the editor."""
    return "face_rig" in arm or any(b.name.endswith(" Upper Deform") and
        b.name[:-len(" Upper Deform")].lower().replace(" ", "_") + "_ik" in arm for b in arm.data.bones)


def serves_ice_cube(arm):
    """Armatures inside an Ice Cube rig only help it and have nothing to pose in the editor."""
    owner = arm.parent
    while owner:
        if owner.type == "ARMATURE" and is_ice_cube(owner):
            return True
        owner = owner.parent
    targets = {getattr(c, "target", None) for p in arm.pose.bones for c in p.constraints}
    return any(t and t.type == "ARMATURE" and t != arm and is_ice_cube(t) for t in targets)


def handle_color(pose):
    """Colour of a control as the editor stores it, blue first."""
    palettes = bpy.context.preferences.themes[0].bone_color_sets
    if hasattr(pose, "color"):
        for color in (pose.color, pose.bone.color):
            if color.palette == "CUSTOM":
                found = color.custom.normal
                break
            if color.palette.startswith("THEME"):
                found = palettes[int(color.palette[5:]) - 1].normal
                break
        else:
            found = None
    else:
        found = pose.bone_group.colors.normal if pose.bone_group and pose.bone_group.color_set != "DEFAULT" else None
    if found:
        red, green, blue = (round(min(max(v, 0), 1) * 255) for v in found)
        return blue << 16 | green << 8 | red
    name = pose.name.lower().replace("-", ".").replace("_", ".").replace(" ", ".")
    left, right = (name.startswith((side + ".", word)) or name.endswith(("." + side, word)) or f".{side}." in name
                   for side, word in (("l", "left"), ("r", "right")))
    return 0xff9944 if left and not right else 0x5050ff if right and not left else 0x55dc86


def saved_pose(pose):
    """Keyframe values of the pose a bone has in the file."""
    place, turn, size = pose.matrix_basis.decompose()
    turn = turn.to_euler("YXZ")
    values = {}
    for axis, name in enumerate("XYZ"):
        for channel, value, rest in (("POS_", place[axis] * 16, 0), ("ROT_", -math.degrees(turn[axis]), 0), ("SCA_", size[axis], 1)):
            if abs(value - rest) > 1e-5:
                values[channel + name] = round(value, 6)
    return values


def export_evaluated(arm, root, tracks, folder, number, resources, texture_issues, warnings, meshes, materials, textures):
    """Export a rig with everything that moves it, for BlenderGraph.hpp to evaluate.

    tracks holds the bones. Keyable custom properties are added to it as
    tracks of their own, whose horizontal position is the value.
    """
    graph, arrays = BlenderGraph.Graph(arm, warnings), BlenderMesh.Arrays()
    sources, groups, rig_textures = {}, {}, []
    exporter = BlenderMesh.Exporter(graph, arrays, warnings, partial(
        shader_uvs, image_of=lambda material: sources.get(material.name) if material else None))
    parts = []
    if meshes:
        found = exporter.objects()

        def add_texture():
            tex_id = uid()
            resources.append(dict(id=tex_id, type="texture", filename="rig_" + tex_id + ".png"))
            rig_textures.append(tex_id)
            return folder / resources[-1]["filename"]

        if materials and textures and any(obj.material_slots for obj, _ in found):
            save_white_texture(add_texture())
            for obj, _ in found:
                for slot in obj.material_slots:
                    material = slot.material
                    if not material or material.name in groups:
                        continue
                    groups[material.name] = len(rig_textures)
                    path = add_texture()
                    sources[material.name], missing = BlenderMaterial.texture(material, path, node_image, save_skin)
                    if missing:
                        texture_issues.append(dict(filename=path.name, object=obj.name, material=material.name,
                                                   source=bpy.path.abspath(missing.filepath)))
        for obj, hide in found:
            slots = {i: groups.get(slot.material.name, 0) if slot.material else 0 for i, slot in enumerate(obj.material_slots)}
            part = exporter.export(obj, hide, slots)
            if part["triangles"]:
                parts.append(part)
    # Exporting meshes adds the objects and drivers they depend on
    profile = graph.profile()
    bones = list(arm.data.bones)
    index = {b.name: i for i, b in enumerate(bones)}
    used = set()
    for part in parts:
        for step in part["steps"]:
            if step["type"] == "armature":
                used.update(arrays.parts[step["bones"]][1].tolist())
    shaped = any(p.custom_shape and not p.bone.hide for p in arm.pose.bones)
    shapes = {}
    for i, b in enumerate(bones):
        pose, track, handle = arm.pose.bones[b.name], tracks[i], profile["handles"][i]
        values = saved_pose(pose)
        if values:
            track["keyframes"] = {"0": values}
        hidden = bool(handle) and (handle["hide"] == 1 or bool(handle["groups"]) and all(g == 0 for g in handle["groups"]))
        points = []
        if pose.custom_shape and not hidden:
            shape = pose.custom_shape
            mesh = shape.data if shape.type == "MESH" else bpy.data.meshes.new_from_object(shape)
            points = wire_points(pose, mesh) if mesh else []
            if mesh and shape.type != "MESH":
                bpy.data.meshes.remove(mesh)
            other = pose.custom_shape_transform
            if other:
                shapes[i] = index[other.name]
        if points:
            track["rig_wire"] = points
            track["rig_color"] = handle_color(pose)
            # Controls that can only do one thing start with the right tool
            still, straight = all(pose.lock_location) or b.use_connect and b.parent is not None, all(pose.lock_rotation)
            if still != straight:
                track["rig_tool"] = 2 if still else 1
        # Bones behind the scenes only show up in searches
        track["rig_control"] = not points and (hidden or shaped or i not in used)
        if not points and (hidden or shaped):
            track["rig_helper"] = True
    for value in profile["properties"]:
        owner = tracks[value["bone"]] if value["bone"] >= 0 else root
        track = timeline(value["name"], owner["id"], -1, root["temp"], Matrix.Identity(4))
        track.update(rig_index=len(tracks), rig_length=0, rig_control=True, rig_mode_role=4,
                     keyframes={"0": {"POS_X": value["value"]} if value["value"] else {}})
        tracks.append(track)
    animation = arm.animation_data
    if animation and (animation.action or len(animation.nla_tracks)):
        warnings.add("Actions are not imported. The rig starts in the pose that the file was saved with.")
    with (folder / f"{number}.bin").open("wb") as output:
        output.write(struct.pack("<4sI", b"MIR3", len(tracks)))
        arrays.write(output)
    root["rig_material_textures"] = rig_textures
    return dict(meshes=[dict(name=part["name"], triangles=part["triangles"]) for part in parts], controls={},
                graph=profile, parts=parts, lattices=exporter.lattices, shapes=shapes)


def export(folder, meshes=True, materials=True, textures=True, hierarchy=True, transforms=True, panel=None):
    scene = bpy.context.scene
    arms = [o for o in scene.objects if o.type == "ARMATURE" and o.data.bones]
    arms = [arm for arm in arms if not serves_ice_cube(arm)]
    if not arms:
        raise ValueError("No armature with bones in the active scene")
    for arm in arms:
        arm.data.pose_position = "REST"
        if "face_rig" in arm:
            # Ice Cube panel choices, the rig starts with them
            for key, value in (panel or {}).items():
                if key in arm:
                    arm[key] = type(arm[key])(value)
            register_rig_properties(arm)
    bpy.context.view_layer.update()
    templates, resources = [], []
    texture_issues = []
    tracks = []
    warnings = set()
    for number, arm in enumerate(arms):
        channels, neutral, sizes = Channels(), {}, (1., 1.)
        if arm.get("face_rig") and hierarchy:
            channels, neutral = live_settings(arm)
            if "minecraft_accurate_scaling" in neutral:
                sizes = []
                for value in (0, 1):
                    choose(arm, minecraft_accurate_scaling=value)
                    sizes.append(display_scale(arm)[0][0])
                # The track of the rig has the size that the file was saved with
                choose(arm, minecraft_accurate_scaling=channels[channels.find("minecraft_accurate_scaling")]["initial"])
                bpy.context.view_layer.update()
        template = uid()
        used = set()
        rig_material_textures = []
        root = timeline(arm.name, "root", number, template, shown_world(arm) if transforms else Matrix.Identity(4))
        # Minecraft skin maps use transparent pixels for empty UV regions.
        # The app's project-wide alpha default may treat those as opaque black,
        # so Blender rig instances use the explicit blend alpha mode.
        root["alpha_mode"] = 0
        if transforms and arm.matrix_world.to_3x3().determinant() < 0:
            warnings.add("Mirrored armature axes may reverse rotation handles.")
        root["rig_index"] = -1
        tracks.append(root)
        bones = list(arm.data.bones)
        ids = {b.name: uid() for b in bones}
        indices = {}
        metadata, binds = [], []
        with io.BytesIO() as stream:
            for i, b in enumerate(bones):
                rest = b.matrix_local
                local = b.parent.matrix_local.inverted() @ rest if hierarchy and b.parent else rest
                parent = ids[b.parent.name] if hierarchy and b.parent else root["id"]
                track = timeline(b.name, parent, -1, template, local)
                track.update(id=ids[b.name], rig_index=i, rig_length=b.length*16)
                if hierarchy:
                    mode = b.inherit_scale
                    modes = {"FULL":0, "NONE":8, "AVERAGE":16, "NONE_LEGACY":32, "FIX_SHEAR":64, "ALIGNED":128}
                    if b.parent and not b.use_inherit_rotation and mode in {"FIX_SHEAR", "ALIGNED"}:
                        warnings.add(f"Inherit Scale {mode} without inherited rotation is approximate under shear.")
                    if b.parent and mode not in modes:
                        warnings.add(f"Inherit Scale {mode} is approximated by FULL. Shear correction is unavailable.")
                    flags = int(b.use_connect and b.parent is not None) | (0 if b.use_local_location else 2)
                    if b.parent:
                        flags |= (0 if b.use_inherit_rotation else 4) | modes.get(mode,0)
                    if flags:
                        track["rig_flags"] = flags
                    if flags & 4:
                        track["rig_arm_rest"] = json.dumps(flat(convert(rest)), allow_nan=False)
                tracks.append(track)
                if b.use_deform:
                    indices[b.name] = i
                metadata.append(dict(name=b.name, head=list(b.head_local), tail=list(b.tail_local),
                                     roll=bpy.types.Bone.AxisRollFromMatrix(rest.to_3x3())[1],
                                     inherit_scale=b.inherit_scale, inherit_rotation=b.use_inherit_rotation,
                                     local_location=b.use_local_location, connected=b.use_connect, hidden=b.hide, deform=b.use_deform))
                binds.append(struct.pack("<16f", *flat(convert(rest).inverted())))
            if hierarchy and not is_ice_cube(arm):
                rig = tracks[-len(bones):]
                data = export_evaluated(arm, root, rig, folder, number, resources, texture_issues, warnings,
                                        meshes, materials, textures)
                tracks.extend(rig[len(bones):])
                root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, **data), ensure_ascii=False,
                                                  allow_nan=False, separators=(",", ":"))
                templates.append(bone_template(template, arm.name))
                continue
            types = range(3) if "arm_type" in neutral else [None]
            fingers = []
            for kind in types if arm.get("face_rig") and hierarchy else []:
                choose(arm, **({} if kind is None else dict(arm_type=kind)))
                bpy.context.view_layer.update()
                fingers.append(finger_constraints(arm))
            choose(arm, **({"arm_type": 0} if "arm_type" in neutral else {}))
            bpy.context.view_layer.update()
            associated = []
            face = set()
            grids, boxes = [], {}
            if meshes:
                if channels:
                    when, masks = reveal_variants(scene, arm, channels, neutral)
                    objects = list(when)
                else:
                    objects, when, masks = list(associated_meshes(scene, arm, warnings)), {}, {}
                if arm.get("face_rig"):
                    face = {o for o in objects if head_mesh(o, arm)}
                shaped, changes = (body_shapes(arm, [o for o in objects if o not in face])
                                   if arm.get("face_rig") else ({}, {}))
                # The viewport level leaves the lips polygonal
                for obj in face:
                    for mod in obj.modifiers:
                        if mod.type == "SUBSURF":
                            mod.levels = max(mod.levels, min(mod.render_levels, 2))
                bpy.context.view_layer.update()
                faces_when = {obj: masked_faces(obj, items) for obj, items in masks.items()}
                projection = dict(planes=[], corners=[], ids=[])
                lids_shut = {}
                if hierarchy and face:
                    grids, boxes, reach, lids_shut = facial_grids(arm, sorted(face, key=lambda o: o.name), channels, when)
                if hierarchy and arm.get("face_rig"):
                    changes["head_squish"] = head_shapes(arm, face)
                    changes.update(face_shapes(arm, face, channels))
                    if lids_shut:
                        changes["emotion_eye_shape", 0, 1] = lids_shut
                conditions = []
                anchors = dict(corners=[], slots=[], bones=[], rests=[], places=[])
                shapes = {key: dict(key=key[0] if isinstance(key, tuple) else key, corners=[], slots=[], known={})
                          for key in changes}
                first_corner = 0
                material_groups, shared_textures = {}, {}
                eye_groups, eye_count = [], 0
                if materials and textures and any(obj.material_slots for obj in objects):
                    tex_id = uid()
                    tex_filename = "rig_" + tex_id + ".png"
                    save_white_texture(folder / tex_filename)
                    resources.append(dict(id=tex_id, type="texture", filename=tex_filename))
                    rig_material_textures.append(tex_id)
                for obj in objects:
                    if any(cages(obj,arm)):
                        warnings.add("Lattice weights are projected to bones. Spline constraints and corrective cages are approximated.")
                    for slot_index, slot in enumerate(obj.material_slots if materials and textures else []):
                        group = len(rig_material_textures)
                        material_groups[(obj.name, slot_index)] = group
                        # The skin covers every body part, one copy of it is enough
                        baked = bakes_from_shader(slot.material)
                        if not baked and slot.material in shared_textures:
                            rig_material_textures.append(shared_textures[slot.material])
                            continue
                        tex_id = uid()
                        tex_filename = "rig_" + tex_id + ".png"
                        missing_image = missing_material_image(slot.material)
                        styles = (bake_eye_styles(obj, slot.material, folder / tex_filename)
                                  if hierarchy and arm.get("face_rig") and "Face Panel" in arm.data.bones else 0)
                        if styles:
                            eye_groups.append(group)
                            eye_count = styles
                        if styles or bake_material(obj, slot.material, folder / tex_filename) or (
                                channels and bake_blush(obj, slot.material, folder / tex_filename)):
                            # The optional eye image may be absent even when the shader is complete
                            missing_image = None
                        else:
                            save_material_texture(slot.material, folder / tex_filename)
                        resource = dict(id=tex_id, type="texture", filename=tex_filename)
                        # Only the player material uses the Minecraft UV layout
                        if "face_rig" in arm and slot.name.partition(".")[0] == "Skin":
                            resource.update(type="skin", player_skin=True)
                        resources.append(resource)
                        if missing_image:
                            texture_issues.append(dict(filename=tex_filename, object=obj.name,
                                material=slot.name, source=bpy.path.abspath(missing_image.filepath)))
                        rig_material_textures.append(tex_id)
                        if not baked:
                            shared_textures[slot.material] = tex_id
                    if obj not in face and any(m.type != "ARMATURE" or m.use_deform_preserve_volume or
                           m.use_bone_envelopes or m.vertex_group for m in obj.modifiers):
                        warnings.add("Modifiers, masks, envelopes and preserve volume are not evaluated.")
                    if obj not in face and obj.data.shape_keys:
                        warnings.add("Only base geometry is imported for shape keys.")
                    part, ranges = mesh_data(obj, arm, indices, stream, materials, textures, used,
                                                material_groups, obj in face,
                                                grids, first_corner, boxes.get(obj), projection,
                                                shaped.get(obj.name),
                                                [(shapes[key], moved[obj.name]) for key, moved in changes.items()
                                                 if hierarchy and obj.name in moved],
                                                anchors if hierarchy and arm.get("face_rig") else None,
                                                indices.get("Body Bendy", -1), faces_when.get(obj))
                    associated.append(part)
                    end = first_corner + part["triangles"] * 3
                    for start, stop, rules in ranges or [[first_corner, end, []]]:
                        if when.get(obj) or rules:
                            conditions.append([start, stop, [*when.get(obj, []), *rules]])
                    first_corner = end
                if face:
                    warnings.add("Ice Cube facial materials are exported as separate textures; Blender drivers and constraints are approximated.")
            if arm.animation_data or any(p.constraints for p in arm.pose.bones):
                warnings.add("Actions and constraints are omitted. Bones start at rest.")
            profile = control_profile(arm, bones, tracks[-len(bones):], used,
                                      bool(arm.get("face_rig")), fingers) if hierarchy else {}
            if profile:
                profile["constraints"] = fingers
                profile["handles_when"] = handle_conditions(arm, channels, bones, tracks[-len(bones):])
                names = [b.name for b in bones]
                profile["parents"] = [names.index(b.parent.name) if b.parent else -1 for b in bones]
            if meshes and profile and "Teeth" in bpy.data.objects and bpy.data.objects["Teeth"] in boxes:
                profile["teeth_box"] = [[float(v)*16 for v in row] for row in reach[bpy.data.objects["Teeth"]]]
            if meshes and projection["corners"] and profile:
                profile["projection"] = projection
            names = [b.name for b in bones]
            if meshes and profile and arm.get("face_rig"):
                styles = {}
                for key, control in (("eyes", "Face Panel"), ("lashes", "Left Eye Blink")):
                    if control in names and arm.data.bones[control].parent:
                        styles[key] = dict(control=names.index(control),
                                           parent=names.index(arm.data.bones[control].parent.name))
                if "eyes" in styles and eye_count:
                    styles["eyes"].update(count=eye_count, groups=eye_groups)
                if "lashes" in styles:
                    ranges, start = [], 0
                    for mesh in associated:
                        end = start + mesh["triangles"] * 3
                        if mesh["name"] in LASH_STYLES:
                            ranges.append([start, end, LASH_STYLES.index(mesh["name"]) + 1])
                        start = end
                    styles["lashes"].update(ranges=ranges, default=int(arm.get("eyelashes", 0)))
                profile["styles"] = styles
            properties = channels
            if profile and meshes:
                profile["parts"] = conditions if arm.get("face_rig") else []
            if profile and channels:
                profile["properties"] = properties
                if "minecraft_accurate_scaling" in neutral:
                    profile["sizes"] = sizes
                if "body_bend_shape" in neutral:
                    choose(arm, body_bend_shape=1)
                    bpy.context.view_layer.update()
                    profile["spine_ease_full"] = bendy_ease(arm)
                    choose(arm, body_bend_shape=0)
            if profile.get("chains"):
                record_folds(arm, profile["chains"], bones)
                if "bend_smoothness" in neutral:
                    choose(arm, bend_smoothness=1)
                    record_folds(arm, profile["chains"], bones, "fold_smooth")
                    choose(arm, bend_smoothness=0)
                for chain in profile["chains"]:
                    prefix = bones[chain["upper"]].name[:-len(" Upper FK")]
                    still, wide = arm_shifts(arm, bones[chain["base"]], types) if "Arm" in prefix else ([[0.]*3], [0.]*3)
                    chain.update(influence=len(properties), shifts=still, shift_width=wide)
                    value = min(max(float(arm[prefix.lower().replace(" ", "_") + "_ik"]), 0.), 1.)
                    properties.append(dict(name=prefix + " IK influence", low=0, high=1, initial=value, step=.01,
                                           target=tracks[len(tracks) - len(bones) + chain["target"]]["id"]))
                if meshes and arm.get("face_rig"):
                    owners = {i: number for number, chain in enumerate(profile["chains"])
                              for i in (*chain["spline"], chain["tip"])}
                    limbs = [next((owners[i] for i in slot if i in owners), -1) for slot in anchors.pop("bones")]
                    profile["anchors"] = dict(anchors, limbs=limbs)
                    profile["shapes"] = []
                    for key, shape in shapes.items():
                        if not shape["corners"] and key != "upper_body_width":
                            continue
                        offsets = [list(offset) for offset in shape.pop("known")]
                        shape.update(offsets=offsets)
                        if isinstance(key, tuple):
                            setting, start, end = key
                            if properties.find(setting) < 0:
                                label, low, high = FACE_SHAPES[setting]
                                properties.add(setting, label, low, high, float(arm[setting]))
                            # The exported vertices belong to the state that the rig was recorded in
                            shape.update(property=properties.find(setting), start=start, end=end, base=float(arm[setting]))
                        elif key in BODY_SHAPES:
                            shape["property"] = properties.add(key, BODY_SHAPES[key][0], 0, BODY_SHAPES[key][1], float(arm[key]))
                        elif properties.find(key) >= 0:
                            shape["gain"] = properties.gain(**{key: (0, 1)})
                        profile["shapes"].append(shape)
                profile["properties"] = properties
            grids = [(name, grid) for name, grid, _ in grids if grid["corners"]]
            corners = stream.getvalue()
            if profile.get("chains"):
                first = len(tracks) - len(bones)
                parents = [names.index(b.parent.name) if b.parent else -1 for b in bones]
                kept = live_bones(tracks[first:], parents, used, profile, [grid for _, grid in grids])
                # Only handles need a track. The editor places the others itself, after the handles
                inner = [i for i in kept if "rig_wire" not in tracks[first + i]] if channels else []
                outer = [i for i in kept if i not in set(inner)]
                kept = outer + inner
                profile["inner"] = len(inner)
                order = {bone: i for i, bone in enumerate(kept)}
                renumber_controls(profile, [grid for _, grid in grids], order)
                corners = renumber_corners(corners, order)
                for i in outer if inner else []:
                    above = parents[i]
                    while above >= 0 and above not in outer:
                        above = parents[above]
                    if above != parents[i]:
                        rest = bones[i].matrix_local
                        tracks[first + i].update(parent=ids[bones[above].name] if above >= 0 else root["id"], rig_rest=json.dumps(
                            flat(convert(bones[above].matrix_local.inverted() @ rest if above >= 0 else rest)), allow_nan=False))
                tracks[first:] = [tracks[first + i] for i in outer]
                for i, track in enumerate(tracks[first:]):
                    track["rig_index"] = i
                if "parents" in profile:
                    profile["parents"] = [order.get(parents[i], -1) for i in kept]
                bones, binds, metadata = ([items[i] for i in kept] for items in (bones, binds, metadata))
            for i, value in enumerate(properties):
                # The horizontal position of these tracks is the value
                track = timeline(value["name"], root["id"], -1, template, Matrix.Identity(4))
                keys = {"POS_X": value["initial"]} if value["initial"] else {}
                if value["step"] == 1:
                    keys["TRANSITION"] = "instant"
                if "target" in value:
                    # Switching a limb takes effect at once unless the transition says otherwise
                    keys["TRANSITION"] = "instant"
                    track["rig_mode_target"] = value.pop("target")
                track.update(rig_index=len(bones) - profile.get("inner", 0) + i, rig_length=0, rig_control=True, rig_mode_role=4, keyframes={"0": keys})
                if "rig_mode_target" not in track:
                    track["rig_helper"] = True
                tracks.append(track)
            with (folder / f"{number}.bin").open("wb") as output:
                output.write(struct.pack("<4sI", b"MIR2", len(bones)))
                output.write(b"".join(binds))
                output.write(corners)
            for name, grid in grids:
                weighted = grid.pop("bones")
                if grid.pop("main", False):
                    # Jaw bones are constrained to Head, outside its hierarchy.
                    grid["follow"] = sorted(i for i in weighted if bones[i].name != "Head"
                        and not any(p.name == "Head" for p in bones[i].parent_recursive))
                    profile["morph"] = grid
                else:
                    profile.setdefault("expressions", []).append(grid)
            root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, meshes=associated, controls=profile),
                                              ensure_ascii=False, allow_nan=False)
            root["rig_material_textures"] = rig_material_textures
        templates.append(bone_template(template, arm.name))
    package = dict(format=38, rig_version=1, timelines=tracks, warnings=sorted(warnings),
                   templates=templates, resources=resources, texture_issues=texture_issues)
    (folder / "rig.json").write_text(json.dumps(package, ensure_ascii=False, allow_nan=False), "utf8")


if __name__ == "__main__":
    folder, mode, *extra = sys.argv[sys.argv.index("--")+1:]
    try:
        export(Path(folder), *(flag == "1" for flag in mode.split(",")),
               panel=json.loads(extra[0]) if extra else None)
    except Exception as exc:
        Path(folder, "error.txt").write_text(str(exc), "utf8")
        raise

