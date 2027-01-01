"""Describes how a Blender rig poses itself, for BlenderGraph.hpp to evaluate.

Imported by BlenderRig.py inside Blender. Everything is stored in Blender units:
bones relative to the armature object, objects relative to the world.
"""
import ast
import math
import re

import bpy
import numpy as np
from mathutils import Matrix

ROTATION_ORDERS = ("XYZ", "XZY", "YXZ", "YZX", "ZXY", "ZYX")
SPACES = {"WORLD": 0, "POSE": 1, "LOCAL": 2, "LOCAL_WITH_PARENT": 3, "CUSTOM": 4, "LOCAL_OWNER_ORIENT": 5}
INHERIT = {"FULL": 0, "NONE": 8, "AVERAGE": 16, "NONE_LEGACY": 32, "FIX_SHEAR": 64, "ALIGNED": 128}
SUPPORTED = {"COPY_LOCATION", "COPY_ROTATION", "COPY_SCALE", "COPY_TRANSFORMS", "LIMIT_LOCATION",
             "LIMIT_ROTATION", "LIMIT_SCALE", "LIMIT_DISTANCE", "TRANSFORM", "CHILD_OF", "STRETCH_TO",
             "DAMPED_TRACK", "TRACK_TO", "LOCKED_TRACK", "MAINTAIN_VOLUME", "ARMATURE", "FLOOR", "PIVOT",
             "ACTION", "IK"}


def flat(matrix):
    return [v for column in matrix.transposed() for v in column]


def rotation_order(mode):
    return ROTATION_ORDERS.index(mode) if mode in ROTATION_ORDERS else 0


class Expression(ast.NodeVisitor):
    """Translate a driver expression into nested lists: [operator, operand...]."""
    BINARY = {ast.Add: "+", ast.Sub: "-", ast.Mult: "*", ast.Div: "/", ast.Mod: "%", ast.Pow: "pow",
              ast.FloorDiv: "//"}
    COMPARE = {ast.Lt: "<", ast.LtE: "<=", ast.Gt: ">", ast.GtE: ">=", ast.Eq: "==", ast.NotEq: "!="}
    CALLS = {"abs", "min", "max", "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sqrt", "pow", "exp",
             "log", "floor", "ceil", "round", "radians", "degrees", "fmod", "int", "float", "bool", "trunc",
             "lerp", "clamp", "smoothstep"}
    NAMES = {"pi": math.pi, "True": 1., "False": 0., "e": math.e}

    def __init__(self, names):
        self.names = names

    def generic_visit(self, node):
        raise ValueError(type(node).__name__)

    def visit_Expression(self, node):
        return self.visit(node.body)

    def visit_Constant(self, node):
        if isinstance(node.value, (bool, int, float)):
            return float(node.value)
        raise ValueError("constant")

    def visit_Name(self, node):
        if node.id in self.names:
            return ["var", self.names.index(node.id)]
        if node.id == "frame":
            return float(bpy.context.scene.frame_current)
        return self.NAMES[node.id]

    def visit_BinOp(self, node):
        return [self.BINARY[type(node.op)], self.visit(node.left), self.visit(node.right)]

    def visit_UnaryOp(self, node):
        value = self.visit(node.operand)
        if isinstance(node.op, ast.USub):
            return ["-", 0., value]
        if isinstance(node.op, ast.UAdd):
            return value
        if isinstance(node.op, ast.Not):
            return ["not", value]
        raise ValueError("unary")

    def visit_BoolOp(self, node):
        return ["or" if isinstance(node.op, ast.Or) else "and", *map(self.visit, node.values)]

    def visit_Compare(self, node):
        parts, left = [], self.visit(node.left)
        for op, right in zip(node.ops, map(self.visit, node.comparators)):
            parts.append([self.COMPARE[type(op)], left, right])
            left = right
        return parts[0] if len(parts) == 1 else ["and", *parts]

    def visit_IfExp(self, node):
        return ["if", self.visit(node.test), self.visit(node.body), self.visit(node.orelse)]

    def visit_Call(self, node):
        name = node.func.id if isinstance(node.func, ast.Name) else node.func.attr
        if name not in self.CALLS or node.keywords:
            raise ValueError(name)
        return [name, *map(self.visit, node.args)]


def driver_curve(curve):
    """The value mapping of a driver's F-Curve: None, [slope, offset] or a list of points."""
    if not curve.modifiers and not curve.keyframe_points:
        return None
    wave = curve.modifiers[0] if len(curve.modifiers) == 1 and not curve.mute else None
    if wave and wave.type == "FNGENERATOR" and not wave.mute and not wave.use_additive and wave.is_valid and \
            not wave.use_restricted_range and not (wave.use_influence and wave.influence < 1):
        return dict(function=wave.function_type, size=wave.amplitude, speed=wave.phase_multiplier,
                    phase=wave.phase_offset, offset=wave.value_offset)
    xs = np.unique(np.concatenate((np.linspace(-10, 10, 2001), np.linspace(-360, 360, 145),
                                   [k.co.x for k in curve.keyframe_points])))
    ys = np.array([curve.evaluate(x) for x in xs])
    slope = curve.evaluate(1.) - curve.evaluate(0.)
    offset = curve.evaluate(0.)
    if np.abs(ys - (slope * xs + offset)).max() <= 1e-4 * max(1, abs(slope)):
        return None if abs(slope - 1) < 1e-6 and abs(offset) < 1e-6 else [float(slope), float(offset)]
    # Keep only the points that bend the line
    keep = [0]
    for i in range(1, len(xs) - 1):
        a, b = keep[-1], i + 1
        span = slice(a, b + 1)
        line = ys[a] + (ys[b] - ys[a]) * (xs[span] - xs[a]) / (xs[b] - xs[a])
        if np.abs(line - ys[span]).max() > 1e-4:
            keep.append(i)
    keep.append(len(xs) - 1)
    return [[float(xs[i]), float(ys[i])] for i in keep]


class Graph:
    def __init__(self, arm, warnings):
        self.arm = arm
        self.warnings = warnings
        self.bones = list(arm.data.bones)
        self.index = {b.name: i for i, b in enumerate(self.bones)}
        self.objects, self.object_index = [], {}
        self.drivers, self.driver_index = [], {}
        self.properties, self.property_index = [], {}
        self.actions = []
        self.curves = {}
        for block in (arm, arm.data):
            self.add_curves(block)
        self.constraint_depth = 0

    # ------------------------------------------------------------- values

    def add_curves(self, block):
        animation = getattr(block, "animation_data", None) if block else None
        for curve in animation.drivers if animation else ():
            self.curves[(block.as_pointer(), curve.data_path.replace("'", '"'), curve.array_index)] = curve

    def value(self, block, path, fallback, index=0):
        """A number, or {"d": driver} when a driver controls it."""
        key = (block.as_pointer(), path.replace("'", '"'), index)
        if key not in self.curves:
            return float(fallback)
        if key not in self.driver_index:
            # Reserve the slot first, drivers can refer to each other
            self.driver_index[key] = len(self.drivers)
            self.drivers.append(None)
            entry = self.driver(self.curves[key])
            if entry is None:
                entry = dict(expression=float(fallback), variables=[], curve=None)
            self.drivers[self.driver_index[key]] = entry
        return {"d": self.driver_index[key]}

    def driver(self, curve):
        driver = curve.driver
        names, variables = [], []
        for variable in driver.variables:
            entry = self.variable(variable)
            if entry is None:
                return None
            names.append(variable.name)
            variables.append(entry)
        if curve.mute:
            return None
        every = [["var", i] for i in range(len(variables))]
        if driver.type == "SCRIPTED":
            try:
                expression = Expression(names).visit(ast.parse(driver.expression.strip(), mode="eval"))
            except (SyntaxError, ValueError, KeyError):
                self.warnings.add(f"Driver expression is not supported and keeps its saved value: {driver.expression[:60]}")
                return None
        elif not every:
            return None
        elif driver.type in {"SUM", "AVERAGE"}:
            expression = ["sum", *every]
            if driver.type == "AVERAGE":
                expression = ["/", expression, float(len(every))]
        else:
            expression = [driver.type.lower(), *every]
        return dict(expression=expression, variables=variables, curve=driver_curve(curve))

    def variable(self, variable):
        targets = variable.targets
        if variable.type == "SINGLE_PROP":
            return self.path_value(targets[0].id, targets[0].data_path)
        if variable.type == "CONTEXT_PROP":
            return None
        refs = []
        for target in targets:
            ref = self.target(target.id, target.bone_target, missing=True)
            if ref is None:
                return None
            refs.append(ref)
        if variable.type == "TRANSFORMS":
            target = targets[0]
            bone = self.arm.pose.bones.get(target.bone_target) if target.id == self.arm else None
            mode = target.rotation_mode
            own = bone.rotation_mode if bone else target.id.rotation_mode
            return dict(kind="transform", target=refs[0], channel=target.transform_type,
                        space={"WORLD_SPACE": 0, "TRANSFORM_SPACE": 1, "LOCAL_SPACE": 2}[target.transform_space],
                        mode=mode, order=rotation_order(own if mode == "AUTO" else mode))
        if variable.type == "ROTATION_DIFF":
            return dict(kind="angle", targets=refs)
        spaces = [{"WORLD_SPACE": 0, "TRANSFORM_SPACE": 1, "LOCAL_SPACE": 2}[t.transform_space] for t in targets]
        return dict(kind="distance", targets=refs, spaces=spaces)

    def path_value(self, block, path):
        """What a driver reads: a custom property, a pose channel or a constant."""
        if not block or not path:
            return None
        path = path.replace("'", '"')
        bone_path = re.match(r'pose\.bones\["((?:[^"\\]|\\.)+)"\](.*)$', path) if block == self.arm else None
        owner, rest = block, path
        bone = None
        if bone_path:
            bone = block.pose.bones.get(bone_path[1].replace('\\"', '"'))
            if not bone:
                return None
            owner, rest = bone, bone_path[2]
        custom = re.fullmatch(r'\["((?:[^"\\]|\\.)+)"\]', rest)
        if custom:
            name = custom[1].replace('\\"', '"')
            if name not in owner.keys() or not isinstance(owner[name], (bool, int, float)):
                return None
            if (block.as_pointer(), path, 0) in self.curves:
                return dict(kind="value", value=self.value(block, path, owner[name]))
            return dict(kind="property", property=self.custom_property(owner, name, bone))
        channel = re.fullmatch(r"\.?(location|rotation_euler|rotation_quaternion|rotation_axis_angle|scale)\[(\d)\]", rest)
        if channel and bone:
            return dict(kind="channel", bone=self.index[bone.name], channel=channel[1], axis=int(channel[2]),
                        order=rotation_order(bone.rotation_mode))
        try:
            value = block.path_resolve(path)
            value = float(value)
        except (ValueError, TypeError, AttributeError):
            return None
        self.add_curves(block)
        element = re.fullmatch(r"(.*)\[(\d+)\]", path)
        if element:
            return dict(kind="value", value=self.value(block, element[1], value, int(element[2])))
        return dict(kind="value", value=self.value(block, path, value))

    def custom_property(self, owner, name, bone):
        key = (owner.as_pointer(), name)
        if key not in self.property_index:
            value = owner[name]
            try:
                ui = owner.id_properties_ui(name).as_dict()
            except (TypeError, AttributeError):
                ui = {}
            low, high = ui.get("soft_min", ui.get("min", 0)), ui.get("soft_max", ui.get("max", 1))
            # Properties without a range hold huge limits
            if not -1e4 < low < 1e4 or not -1e4 < high < 1e4 or low >= high:
                low, high = (0, 1) if isinstance(value, int) else (-10, 10)
            self.property_index[key] = len(self.properties)
            self.properties.append(dict(name=name.strip(), bone=self.index[bone.name] if bone else -1,
                                        min=float(min(low, value)), max=float(max(high, value)), value=float(value),
                                        default=float(ui.get("default", value) if isinstance(ui.get("default", value), (int, float)) else value),
                                        step=.01 if isinstance(value, float) else 1))
        return self.property_index[key]

    # ------------------------------------------------------------ targets

    def target(self, obj, bone="", missing=False):
        """Reference to a bone of this armature ({"b": i}) or to an object ({"o": i})."""
        if not obj:
            return None
        if obj == self.arm:
            if bone in self.index:
                return {"b": self.index[bone]}
            return None if bone and missing else {"a": 1}
        if obj.type == "ARMATURE" and bone:
            pose = obj.pose.bones.get(bone)
            if not pose:
                return None
            self.warnings.add(f'Controls that follow another armature ("{obj.name}") stay where that armature was saved.')
            return self.fixed(obj.matrix_world @ pose.matrix, pose.length)
        return {"o": self.add_object(obj)}

    def fixed(self, matrix, length=0.):
        self.objects.append(dict(name="", matrix=flat(matrix), length=length))
        return {"o": len(self.objects) - 1}

    def follows_rig(self, obj, seen=()):
        if obj is None or obj in seen:
            return False
        if obj == self.arm:
            return True
        seen = (*seen, obj)
        return self.follows_rig(obj.parent, seen) or any(
            self.follows_rig(getattr(c, "target", None), seen) or
            any(self.follows_rig(t.target, seen) for t in getattr(c, "targets", ()))
            for c in obj.constraints if not c.mute)

    def add_object(self, obj):
        key = obj.as_pointer()
        if key in self.object_index:
            return self.object_index[key]
        number = self.object_index[key] = len(self.objects)
        self.objects.append(None)
        self.add_curves(obj)
        if not self.follows_rig(obj):
            self.objects[number] = dict(name=obj.name, matrix=flat(obj.matrix_world), length=0.)
            return number
        parent, offset = None, Matrix.Identity(4)
        if obj.parent == self.arm and obj.parent_type == "BONE" and obj.parent_bone in self.index:
            bone = self.arm.data.bones[obj.parent_bone]
            parent = {"b": self.index[obj.parent_bone]}
            # A child sits at the tail, unless it is parented relative to the rest pose
            offset = bone.matrix_local.inverted() if bone.use_relative_parent else Matrix.Translation((0, bone.length, 0))
        elif obj.parent == self.arm:
            parent = {"a": 1}
        elif obj.parent:
            parent = {"o": self.add_object(obj.parent)}
        entry = dict(name=obj.name, parent=parent, offset=flat(offset @ obj.matrix_parent_inverse),
                     basis=flat(obj.matrix_basis), order=rotation_order(obj.rotation_mode), length=0.)
        self.objects[number] = entry
        entry["constraints"] = self.constraints(obj)
        return number

    # -------------------------------------------------------- constraints

    def constraints(self, owner):
        pose = isinstance(owner, bpy.types.PoseBone)
        found = []
        for c in owner.constraints:
            prefix = f'pose.bones["{owner.name}"].constraints["{c.name}"]' if pose else f'constraints["{c.name}"]'
            block = self.arm if pose else owner
            number = lambda name, index=0: self.value(
                block, f"{prefix}.{name}", getattr(c, name)[index] if hasattr(getattr(c, name), "__len__") else getattr(c, name), index)
            mute = number("mute")
            if (block.as_pointer(), prefix + ".enabled", 0) in self.curves:
                mute = {"n": number("enabled")}  # The opposite of mute
            influence = number("influence")
            if mute == 1 or influence == 0:
                continue
            if c.type not in SUPPORTED:
                self.warnings.add(f"{c.type.replace('_', ' ').title()} constraints are not evaluated.")
                continue
            entry = self.constraint(c, number, owner)
            if entry is None:
                continue
            entry.update(type=c.type, influence=influence, mute=mute, own=SPACES[c.owner_space],
                         space=SPACES[getattr(c, "target_space", "WORLD")])
            if c.type == "CHILD_OF":
                entry["space"] = 0  # The parent is always read in the world
            if 4 in (entry["own"], entry["space"]):
                entry["custom"] = self.target(c.space_object, c.space_subtarget) or {"a": 1}
            found.append(entry)
        return found

    def constraint(self, c, number, owner):
        flags = lambda *names: [bool(getattr(c, n)) for n in names]
        numbers = lambda *names: [number(n) for n in names]
        xyz = lambda pattern: [number(pattern.format(a)) for a in "xyz"]
        axes = lambda pattern: [bool(getattr(c, pattern.format(a))) for a in "xyz"]
        entry = {}
        if hasattr(c, "target") and c.type != "ACTION":
            entry["target"] = self.target(c.target, getattr(c, "subtarget", ""), missing=True)
            if entry["target"] is None and c.type != "PIVOT":
                return None
            entry["head_tail"] = number("head_tail") if hasattr(c, "head_tail") else 0.
            if c.target and c.target.type == "ARMATURE" and getattr(c, "use_bbone_shape", False):
                self.warnings.add("Constraints follow the straight bone, not its B-Bone shape.")
        kind = c.type
        if kind == "COPY_LOCATION":
            entry.update(use=axes("use_{}"), invert=axes("invert_{}"), offset=c.use_offset)
        elif kind == "COPY_ROTATION":
            entry.update(use=axes("use_{}"), invert=axes("invert_{}"), mix=c.mix_mode,
                         order=-1 if c.euler_order == "AUTO" else rotation_order(c.euler_order))
        elif kind == "COPY_SCALE":
            entry.update(use=axes("use_{}"), power=number("power"), offset=c.use_offset, add=c.use_add,
                         uniform=c.use_make_uniform)
        elif kind == "COPY_TRANSFORMS":
            entry.update(mix=c.mix_mode, shear=not c.remove_target_shear)
        elif kind in {"LIMIT_LOCATION", "LIMIT_ROTATION", "LIMIT_SCALE"}:
            if kind == "LIMIT_ROTATION":
                use = axes("use_limit_{}")
                entry.update(low=[u for u in use], high=[u for u in use], legacy=getattr(c, "use_legacy_behavior", True),
                             order=-1 if c.euler_order == "AUTO" else rotation_order(c.euler_order))
            else:
                entry.update(low=axes("use_min_{}"), high=axes("use_max_{}"))
            entry.update(min=xyz("min_{}"), max=xyz("max_{}"))
        elif kind == "LIMIT_DISTANCE":
            entry.update(distance=number("distance"), mode=c.limit_mode)
        elif kind == "TRANSFORM":
            suffix = {"LOCATION": "", "ROTATION": "_rot", "SCALE": "_scale"}
            source, result = suffix[c.map_from], suffix[c.map_to]
            entry.update(source=c.map_from, result=c.map_to, extrapolate=c.use_motion_extrapolate,
                         from_mode=c.from_rotation_mode, axes=["XYZ".index(getattr(c, f"map_to_{a}_from")) for a in "xyz"],
                         from_min=xyz("from_min_{}" + source), from_max=xyz("from_max_{}" + source),
                         to_min=xyz("to_min_{}" + result), to_max=xyz("to_max_{}" + result),
                         order=-1 if c.to_euler_order == "AUTO" else rotation_order(c.to_euler_order),
                         mix={"LOCATION": c.mix_mode, "ROTATION": c.mix_mode_rot, "SCALE": c.mix_mode_scale}[c.map_to])
        elif kind == "CHILD_OF":
            entry.update(use=axes("use_location_{}") + axes("use_rotation_{}") + axes("use_scale_{}"),
                         inverse=flat(c.inverse_matrix))
            if c.set_inverse_pending:
                self.warnings.add("A Child Of constraint still waits for its inverse to be set.")
        elif kind == "STRETCH_TO":
            entry.update(rest=number("rest_length"), bulge=number("bulge"), volume=c.volume, plane=c.keep_axis,
                         limits=flags("use_bulge_min", "use_bulge_max"),
                         range=numbers("bulge_min", "bulge_max", "bulge_smooth"))
        elif kind == "DAMPED_TRACK":
            entry.update(axis="XYZ".index(c.track_axis[-1]), negative="NEGATIVE" in c.track_axis)
        elif kind == "TRACK_TO":
            entry.update(axis="XYZ".index(c.track_axis[-1]), negative="NEGATIVE" in c.track_axis,
                         up="XYZ".index(c.up_axis[-1]), target_z=c.use_target_z)
        elif kind == "LOCKED_TRACK":
            entry.update(axis="XYZ".index(c.track_axis[-1]), negative="NEGATIVE" in c.track_axis,
                         lock="XYZ".index(c.lock_axis[-1]))
        elif kind == "MAINTAIN_VOLUME":
            entry.update(axis="XYZ".index(c.free_axis[-1]), volume=number("volume"), mode=c.mode)
        elif kind == "FLOOR":
            entry.update(axis="XYZ".index(c.floor_location[-1]), negative="NEGATIVE" in c.floor_location,
                         offset=number("offset"), rotation=c.use_rotation)
        elif kind == "PIVOT":
            entry.update(offset=[number("offset", i) for i in range(3)], relative=c.use_relative_location,
                         range=c.rotation_range)
        elif kind == "ARMATURE":
            targets = []
            for i, t in enumerate(c.targets):
                ref = self.target(t.target, t.subtarget, missing=True)
                if ref is None or "b" not in ref:
                    continue
                path = f'pose.bones["{owner.name}"].constraints["{c.name}"].targets[{i}].weight'
                targets.append(dict(target=ref, weight=self.value(self.arm, path, t.weight)))
            if not targets:
                return None
            entry.update(targets=targets, volume=c.use_deform_preserve_volume, current=c.use_current_location)
            entry.pop("target", None)
        elif kind == "ACTION":
            return self.action_constraint(c, number, owner)
        elif kind == "IK":
            if c.ik_type != "COPY_POSE":
                self.warnings.add("Only Copy Pose IK is evaluated.")
                return None
            entry.update(chain=c.chain_count, tail=c.use_tail, location=c.use_location, rotation=c.use_rotation,
                         stretch=c.use_stretch, iterations=c.iterations, weight=c.weight, orient=c.orient_weight,
                         pole=self.target(c.pole_target, c.pole_subtarget, missing=True) if c.pole_target else None,
                         pole_angle=number("pole_angle"))
        return entry

    def action_constraint(self, c, number, owner):
        """Sample the pose that an action gives the owner."""
        if not c.action or not isinstance(owner, bpy.types.PoseBone):
            return None
        target = self.target(c.target, c.subtarget, missing=True)
        if target is None and not c.use_eval_time:
            return None
        channels = {"location": [0.] * 3, "rotation_quaternion": [1., 0., 0., 0.], "rotation_euler": [0.] * 3, "scale": [1.] * 3}
        curves = {}
        prefix = f'pose.bones["{owner.name}"].'
        try:
            source = list(c.action.fcurves)
        except AttributeError:
            source = [f for layer in c.action.layers for strip in layer.strips for bag in strip.channelbags for f in bag.fcurves]
        for f in source:
            if f.data_path.startswith(prefix) and f.data_path[len(prefix):] in channels:
                curves[(f.data_path[len(prefix):], f.array_index)] = f
        if not curves:
            return None
        first, last = c.frame_start, c.frame_end
        frames = np.linspace(first, last, min(max(abs(last - first), 1) * 2, 256) + 1)
        samples = []
        from mathutils import Euler, Quaternion
        for frame in frames:
            at = {name: [curves[(name, i)].evaluate(frame) if (name, i) in curves else v for i, v in enumerate(default)]
                  for name, default in channels.items()}
            if owner.rotation_mode in ROTATION_ORDERS:
                rotation = Euler(at["rotation_euler"], owner.rotation_mode).to_matrix()
            else:
                rotation = Quaternion(at["rotation_quaternion"]).normalized().to_matrix()
            samples.append(flat(Matrix.LocRotScale(at["location"], rotation, at["scale"])))
        self.actions.append(samples)
        return dict(target=target, head_tail=0., samples=len(self.actions) - 1, channel=c.transform_channel,
                    min=number("min"), max=number("max"), mix=c.mix_mode,
                    time=number("eval_time") if c.use_eval_time else None)

    # -------------------------------------------------------------- bones

    def bone(self, number, bone):
        pose = self.arm.pose.bones[bone.name]
        flags = int(bone.use_connect and bone.parent is not None) | (0 if bone.use_local_location else 2)
        if bone.parent:
            flags |= (0 if bone.use_inherit_rotation else 4) | INHERIT.get(bone.inherit_scale, 0)
        entry = dict(parent=self.index[bone.parent.name] if bone.parent else -1, rest=flat(bone.matrix_local),
                     flags=flags, length=bone.length, order=rotation_order(pose.rotation_mode),
                     constraints=self.constraints(pose))
        # Keep unconnected axes editable when only one component is driven
        path = pose.path_from_id("location")
        driven = [self.value(self.arm, path, pose.location[i], i) for i in range(3)]
        if any(isinstance(v, dict) for v in driven):
            entry["location"] = driven
        locks = [a for a in "xyz" if getattr(pose, f"lock_ik_{a}")]
        limits = {a: [getattr(pose, f"ik_min_{a}"), getattr(pose, f"ik_max_{a}")] for a in "xyz"
                  if getattr(pose, f"use_ik_limit_{a}")}
        stiffness = [getattr(pose, f"ik_stiffness_{a}") for a in "xyz"]
        if locks or limits or pose.ik_stretch or any(stiffness):
            entry["ik"] = dict(lock=["xyz".index(a) for a in locks], stretch=pose.ik_stretch, stiffness=stiffness,
                               limit=[[ "xyz".index(a), *v] for a, v in limits.items()])
        if bone.bbone_segments > 1:
            entry["bbone"] = self.bendy(bone, pose)
        return entry

    def bendy(self, bone, pose):
        def handle(kind, custom, neighbour):
            if kind == "AUTO":
                return self.index[neighbour.name] if neighbour else -1
            return self.index[custom.name] if custom else -1
        path = f'pose.bones["{bone.name}"].'
        children = [b for b in bone.children if b.use_connect]
        entry = dict(segments=min(bone.bbone_segments, 32),
                     start=handle(bone.bbone_handle_type_start, bone.bbone_custom_handle_start,
                                  bone.parent if bone.use_connect else None),
                     end=handle(bone.bbone_handle_type_end, bone.bbone_custom_handle_end, children[0] if len(children) == 1 else None),
                     types=[bone.bbone_handle_type_start, bone.bbone_handle_type_end],
                     scale_easing=bone.use_scale_easing, end_roll=bone.use_endroll_as_inroll,
                     handle_scale=[[*bone.bbone_handle_use_scale_start, bone.bbone_handle_use_ease_start],
                                   [*bone.bbone_handle_use_scale_end, bone.bbone_handle_use_ease_end]])
        names = ("bbone_easein", "bbone_easeout", "bbone_rollin", "bbone_rollout", "bbone_curveinx", "bbone_curveinz",
                 "bbone_curveoutx", "bbone_curveoutz")
        entry["rest"] = [getattr(bone, n) for n in names]
        entry["pose"] = [self.value(self.arm, path + n, getattr(pose, n)) for n in names]
        entry["rest_scale"] = [*bone.bbone_scalein, *bone.bbone_scaleout]
        entry["pose_scale"] = [self.value(self.arm, path + n, getattr(pose, n)[i], i)
                               for n in ("bbone_scalein", "bbone_scaleout") for i in range(3)]
        return entry

    def handles(self):
        """When each control is shown: a hide flag and the collections it belongs to."""
        shown = []
        data = self.arm.data
        for bone in self.bones:
            hide = self.value(data, f'bones["{bone.name}"].hide', bone.hide)
            groups = []
            for c in bone.collections:
                while c:
                    path = f'collections_all["{c.name}"].is_visible'
                    alternative = f'collections["{c.name}"].is_visible'
                    use = path if (data.as_pointer(), path, 0) in self.curves else alternative
                    groups.append(self.value(data, use, c.is_visible))
                    break
            shown.append(dict(hide=hide, groups=groups) if groups or hide != 0. else None)
        return shown

    # -------------------------------------------------------------- order

    def order(self, bones):
        """Evaluation order of bones, IK chains, objects and drivers."""
        chains, owner = [], {}
        for i, bone in enumerate(bones):
            for c in bone["constraints"]:
                if c["type"] != "IK" or c["influence"] == 0:
                    continue
                chain, at = [], i if c["tail"] else bone["parent"]
                while at >= 0 and (not c["chain"] or len(chain) < c["chain"]):
                    chain.append(at)
                    at = bones[at]["parent"]
                if chain:
                    c["bones"] = chain[::-1]
                    chains.append(dict(bones=set(chain), solves=[(chain[-1], i, bone["constraints"].index(c))]))
        # Chains that share bones are solved together, root by root
        merged = []
        for chain in chains:
            for other in [m for m in merged if m["bones"] & chain["bones"]]:
                chain["bones"] |= other["bones"]
                chain["solves"] = other["solves"] + chain["solves"]
                merged.remove(other)
            merged.append(chain)
        for number, chain in enumerate(merged):
            chain["solves"].sort(key=lambda s: (s[0], s[1]))
            for bone in chain["bones"]:
                owner[bone] = number

        def bone_node(i):
            return ("chain", owner[i]) if i in owner else ("bone", i)

        def refs(value):
            # Everything an exported entry refers to, drivers included
            if isinstance(value, dict):
                if set(value) == {"b"}:
                    yield bone_node(value["b"])
                elif set(value) == {"o"}:
                    yield ("object", value["o"])
                elif set(value) == {"d"}:
                    yield ("driver", value["d"])
                else:
                    if value.get("kind") == "transform" and value["space"] == 1:
                        return  # Reads the keyed value, not the result
                    for v in value.values():
                        yield from refs(v)
            elif isinstance(value, list):
                for v in value:
                    if isinstance(v, (dict, list)):
                        yield from refs(v)

        def needs(node):
            kind, i = node
            if kind == "bone":
                if bones[i]["parent"] >= 0:
                    yield bone_node(bones[i]["parent"])
                yield from refs(bones[i].get("location"))
                yield from refs(bones[i]["constraints"])
            elif kind == "chain":
                for b in sorted(merged[i]["bones"]):
                    if bones[b]["parent"] >= 0:
                        yield bone_node(bones[b]["parent"])
                    yield from refs(bones[b].get("location"))
                    yield from refs(bones[b]["constraints"])
                for _, tip, c in merged[i]["solves"]:
                    yield from refs(bones[tip]["constraints"][c])
            elif kind == "object":
                yield from refs({k: v for k, v in self.objects[i].items() if k in ("parent", "constraints")})
            else:
                yield from refs(self.drivers[i]["variables"])

        result, state = [], {}

        def visit(start):
            stack = [(start, None)]
            while stack:
                node, pending = stack.pop()
                if pending is None:
                    if node in state:
                        continue
                    state[node] = 1
                    pending = iter(list(needs(node)))
                for other in pending:
                    if other not in state:
                        stack.append((node, pending))
                        stack.append((other, None))
                        break
                else:
                    state[node] = 2
                    result.append(list(node))

        for i in range(len(bones)):
            visit(bone_node(i))
        for i in range(len(self.objects)):
            visit(("object", i))
        for i in range(len(self.drivers)):
            visit(("driver", i))
        return result, [dict(bones=sorted(m["bones"]), solves=[[t, c] for _, t, c in m["solves"]]) for m in merged]

    def profile(self):
        bones = [self.bone(i, b) for i, b in enumerate(self.bones)]
        shown = self.handles()
        # Collecting the handles may have added drivers, so order comes last
        order, chains = self.order(bones)
        return dict(version=1, world=flat(self.arm.matrix_world), bones=bones, objects=self.objects, drivers=self.drivers,
                    properties=self.properties, actions=self.actions, chains=chains, order=order, handles=shown)
