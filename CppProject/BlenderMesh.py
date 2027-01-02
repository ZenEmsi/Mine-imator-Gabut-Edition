"""Exports the meshes of any rig with everything that can deform them.

Imported by BlenderRig.py inside Blender and evaluated by BlenderMesh.hpp. A mesh
is stored before its first deforming modifier, followed by the steps after it.
"""
import bpy
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

from BlenderGraph import flat

# These leave every vertex where it is
SURFACE_ONLY = {"UV_WARP", "WEIGHTED_NORMAL", "DATA_TRANSFER", "VERTEX_WEIGHT_EDIT", "VERTEX_WEIGHT_MIX",
                "VERTEX_WEIGHT_PROXIMITY", "NORMAL_EDIT", "UV_PROJECT"}
BASES = {"KEY_LINEAR": 0, "KEY_CARDINAL": 1, "KEY_BSPLINE": 2, "KEY_CATMULL_ROM": 3}


def coordinates(mesh):
    points = np.empty(len(mesh.vertices) * 3, np.float32)
    mesh.vertices.foreach_get("co", points)
    return points.reshape(-1, 3).astype(np.float64)


def transformed(matrix, points):
    matrix = np.array(matrix)
    return points @ matrix[:3, :3].T + matrix[:3, 3]


class Arrays:
    """Numbers that are too many for JSON, referred to by their position."""

    def __init__(self):
        self.parts = []

    def floats(self, values):
        self.parts.append((0, np.ascontiguousarray(values, "<f4").ravel()))
        return len(self.parts) - 1

    def integers(self, values):
        self.parts.append((1, np.ascontiguousarray(values, "<i4").ravel()))
        return len(self.parts) - 1

    def write(self, stream):
        stream.write(np.array([len(self.parts)], "<u4").tobytes())
        for kind, values in self.parts:
            stream.write(np.array([kind, len(values)], "<u4").tobytes())
            stream.write(values.tobytes())


class Probe:
    """A detached copy of an object whose modifiers can be tried one by one."""

    def __init__(self, obj, mesh=None):
        self.obj = obj.copy()
        self.obj.data = mesh or obj.data.copy()
        self.obj.animation_data_clear()
        if not mesh and self.obj.data.shape_keys:
            self.obj.shape_key_clear()
        matrix = obj.matrix_world.copy()
        self.obj.parent = None
        self.obj.constraints.clear()
        self.obj.hide_viewport = self.obj.hide_render = False
        self.obj.matrix_world = matrix
        bpy.context.scene.collection.objects.link(self.obj)
        self.obj.hide_set(False)

    def enable(self, names):
        for modifier in self.obj.modifiers:
            modifier.show_viewport = modifier.name in names

    def evaluated(self):
        bpy.context.view_layer.update()
        return self.obj.evaluated_get(bpy.context.evaluated_depsgraph_get())

    def points(self, source=None):
        if source is not None:
            self.obj.data.vertices.foreach_set("co", np.ascontiguousarray(source, np.float32).ravel())
            self.obj.data.update()
        return coordinates(self.evaluated().data)

    def mesh(self):
        return bpy.data.meshes.new_from_object(self.evaluated(), preserve_all_data_layers=True,
                                               depsgraph=bpy.context.evaluated_depsgraph_get())

    def remove(self):
        data = self.obj.data
        bpy.data.objects.remove(self.obj)
        if not data.users:
            bpy.data.meshes.remove(data)


def vertex_weights(mesh, groups, allowed):
    """Weights of the groups in allowed ({group index: bone}) as offsets, bones and weights."""
    offsets, bones, weights = [0], [], []
    for vertex in mesh.vertices:
        for g in vertex.groups:
            if g.group in allowed and g.weight > 0:
                bones.append(allowed[g.group])
                weights.append(g.weight)
        offsets.append(len(bones))
    return offsets, bones, weights


def group_mask(obj, mesh, name, invert=False):
    """Strength of a modifier on every vertex, or None when it covers everything."""
    group = obj.vertex_groups.get(name) if name else None
    if not group:
        return None
    mask = np.zeros(len(mesh.vertices), np.float32)
    for vertex in mesh.vertices:
        for g in vertex.groups:
            if g.group == group.index:
                mask[vertex.index] = g.weight
    return 1 - mask if invert else mask


def linear_step(probe, rest, result):
    """How each output vertex blends the input vertices, or None if it does not.

    Vertices far enough apart are tested together: one channel carries the
    weight, another the weight times the number of the vertex.
    """
    mesh, count = probe.obj.data, len(rest)
    near = [set() for _ in range(count)]
    for polygon in mesh.polygons:
        for v in polygon.vertices:
            near[v].update(polygon.vertices)
    for edge in mesh.edges:
        a, b = edge.vertices
        near[a].add(b)
        near[b].add(a)
    colors, used = [-1] * count, 0
    for v in range(count):
        ring, seen = {v}, {v}
        for _ in range(5):
            ring = set().union(*(near[x] for x in ring)) - seen
            seen |= ring
        taken = {colors[x] for x in seen}
        color = next(c for c in range(used + 1) if c not in taken)
        colors[v] = color
        used = max(used, color + 1)
    if used > 400:
        return None
    colors = np.array(colors)
    rows, columns, weights = [], [], []
    for color in range(used):
        source = np.zeros((count, 3))
        chosen = np.flatnonzero(colors == color)
        source[chosen, 0] = 1
        source[chosen, 1] = chosen / count
        out = probe.points(source)
        if len(out) != len(result):
            return None
        hit = np.flatnonzero(np.abs(out[:, 0]) > 1e-5)
        which = np.rint(out[hit, 1] / out[hit, 0] * count).astype(int)
        if len(which) and (which.min() < 0 or which.max() >= count):
            return None
        rows.append(hit)
        columns.append(which)
        weights.append(out[hit, 0])
    rows, columns, weights = map(np.concatenate, (rows, columns, weights))
    rebuilt = np.zeros_like(result)
    np.add.at(rebuilt, rows, rest[columns] * weights[:, None])
    if np.abs(rebuilt - result).max() > 1e-4 * max(1, np.abs(rest).max()):
        return None
    order = np.argsort(rows, kind="stable")
    offsets = np.concatenate(([0], np.cumsum(np.bincount(rows, minlength=len(result)))))
    return offsets, columns[order], weights[order]


def bound_step(probe, rest, result):
    """Attach each output vertex to an input triangle and its normal.

    Surfaces that touch look the same at rest, so the closest triangles are
    compared on slightly changed shapes and the one that keeps up best is used.
    """
    mesh = probe.obj.data
    mesh.vertices.foreach_set("co", rest.astype(np.float32).ravel())
    mesh.calc_loop_triangles()
    triangles = np.array([t.vertices[:] for t in mesh.loop_triangles], np.int32).reshape(-1, 3)
    if not len(triangles) or not len(result):
        return np.zeros((len(result), 3), np.int32), np.tile((1., 0, 0), (len(result), 1))
    a, b, c = (rest[triangles[:, i]] for i in range(3))
    edges = np.concatenate([np.linalg.norm(b - a, axis=1), np.linalg.norm(c - a, axis=1)])
    edges = edges[edges > 1e-9]
    step = float(np.median(edges)) * .05 if len(edges) else 0
    random = np.random.default_rng(1)
    samples = []
    for _ in range(4):
        shape = rest + random.uniform(-step, step, rest.shape)
        out = probe.points(shape)
        if len(out) == len(result):
            samples.append((shape, out))
    tree = BVHTree.FromPolygons([Vector(p) for p in rest], triangles.tolist())
    size = max(float(np.ptp(rest, axis=0).max()), 1e-6)

    def frame(shape, corner):
        p, q, r = shape[corner]
        u, v = q - p, r - p
        normal = np.cross(u, v)
        length = np.linalg.norm(normal)
        return p, np.array([u, v, normal / length if length else normal]).T

    corners, places = [], []
    for i, point in enumerate(result):
        target = Vector(point)
        _, _, index, distance = tree.find_nearest(target)
        if index is None:
            corners.append((0, 0, 0))
            places.append((0, 0, 0))
            continue
        near = {index} | {hit[2] for hit in tree.find_nearest_range(target, distance + size * 1e-4 + step * .1)} if samples else {index}
        best = None
        for candidate in sorted(near, key=lambda t: t != index)[:40]:
            corner = triangles[candidate]
            origin, grid = frame(rest, corner)
            try:
                place = np.linalg.solve(grid, point - origin)
            except np.linalg.LinAlgError:
                continue
            if np.abs(place[:2]).max() > 20:
                continue
            error = 0
            for shape, out in samples:
                start, turned = frame(shape, corner)
                error += np.linalg.norm(start + turned @ place - out[i])
            if best is None or error < best[0] - 1e-9:
                best = error, corner, place
        corners.append(best[1] if best else triangles[index])
        places.append(best[2] if best else (0, 0, 0))
    return np.array(corners, np.int32), np.array(places)


def projection_plane(uvs, points):
    """A flat projection from positions to texture coordinates, if there is one."""
    rows = np.c_[points, np.ones(len(points))]
    plane = np.linalg.lstsq(rows, uvs, rcond=None)[0]
    return plane if np.abs(rows @ plane - uvs).max() < 2e-3 else None


class Exporter:
    def __init__(self, graph, arrays, warnings, shader_uvs):
        self.graph, self.arrays, self.warnings, self.shader_uvs = graph, arrays, warnings, shader_uvs
        self.arm = graph.arm
        self.allowed = {name: i for name, i in graph.index.items() if self.arm.data.bones[name].use_deform}
        self.lattices, self.lattice_index = [], {}

    # ------------------------------------------------------- which objects

    def layers(self, obj):
        """True when a visible collection of the view layer holds the object."""
        def search(layer):
            if layer.exclude or layer.hide_viewport or layer.collection.hide_viewport:
                return False
            return obj.name in layer.collection.objects or any(map(search, layer.children))
        return search(bpy.context.view_layer.layer_collection)

    def objects(self):
        found = []
        for obj in bpy.context.scene.objects:
            if obj.type not in {"MESH", "CURVE", "SURFACE", "FONT", "META"}:
                continue
            attached = self.graph.follows_rig(obj) or any(
                m.type in {"ARMATURE", "LATTICE"} and m.object and self.graph.follows_rig(m.object) for m in obj.modifiers)
            if not attached or not self.layers(obj) or obj.hide_get() and not obj.hide_viewport:
                continue
            self.graph.add_curves(obj)
            hide = self.graph.value(obj, "hide_viewport", obj.hide_viewport)
            render = self.graph.value(obj, "hide_render", obj.hide_render)
            # Rigs switch parts such as armour through either of these
            if isinstance(hide, float) and (hide or render == 1.):
                continue
            found.append((obj, hide))
        return found

    # ------------------------------------------------------------ lattices

    def lattice(self, obj):
        if obj.name in self.lattice_index:
            return self.lattice_index[obj.name]
        data = obj.data
        points = np.array([p.co[:] for p in data.points])
        count = len(points)
        entry = dict(object=self.graph.add_object(obj), size=[data.points_u, data.points_v, data.points_w],
                     basis=[BASES[getattr(data, "interpolation_type_" + a)] for a in "uvw"],
                     low=points[0].tolist(), high=points[-1].tolist(), outside=data.use_outside)
        base = np.array([p.co_deform[:] for p in data.points])
        entry["keys"], base = self.keys(obj, data.shape_keys, base, lambda p: p, [v.groups for v in data.points])
        entry["points"] = self.arrays.floats(base)
        for modifier in obj.modifiers:
            if modifier.type == "ARMATURE" and modifier.object == self.arm and modifier.show_viewport:
                allowed = {g.index: self.allowed[g.name] for g in obj.vertex_groups if g.name in self.allowed}
                offsets, bones, weights = [0], [], []
                for point in data.points:
                    for g in point.groups:
                        if g.group in allowed and g.weight > 0:
                            bones.append(allowed[g.group])
                            weights.append(g.weight)
                    offsets.append(len(bones))
                entry["skin"] = [self.arrays.integers(offsets), self.arrays.integers(bones), self.arrays.floats(weights)]
            elif modifier.show_viewport:
                self.warnings.add("Some modifiers on lattices are not evaluated.")
        if data.vertex_group and data.vertex_group in obj.vertex_groups:
            group = obj.vertex_groups[data.vertex_group].index
            entry["mask"] = self.arrays.floats([next((g.weight for g in p.groups if g.group == group), 0.) for p in data.points])
        assert len(base) == count
        self.lattice_index[obj.name] = len(self.lattices)
        self.lattices.append(entry)
        return len(self.lattices) - 1

    # ---------------------------------------------------------- shape keys

    def keys(self, obj, keys, base, through, groups):
        """Driven shape keys as offsets. Keys with a fixed value go straight into the base."""
        if not keys or not keys.use_relative:
            if keys:
                self.warnings.add("Absolute shape keys stay at their saved time.")
            return [], through(base)
        self.graph.add_curves(keys)
        blocks = keys.key_blocks
        shape = {}
        for block in blocks:
            data = np.empty(len(block.data) * 3, np.float32)
            block.data.foreach_get("co", data)
            shape[block.name] = data.reshape(-1, 3).astype(np.float64)
        base = shape[keys.reference_key.name]
        fixed, moving = base.copy(), []
        for block in blocks:
            if block == keys.reference_key:
                continue
            path = f'key_blocks["{block.name}"]'
            value = self.graph.value(keys, path + ".value", block.value)
            mute = self.graph.value(keys, path + ".mute", block.mute)
            if value == 0 or mute == 1:
                continue
            delta = shape[block.name] - shape[block.relative_key.name]
            group = obj.vertex_groups.get(block.vertex_group) if block.vertex_group else None
            if group:
                delta *= np.array([next((g.weight for g in v if g.group == group.index), 0.) for v in groups])[:, None]
            if np.abs(delta).max() < 1e-7:
                continue
            if isinstance(value, float) and mute == 0:
                fixed += delta * value
            else:
                moving.append((value, mute, delta, block.slider_min, block.slider_max))
        start = through(fixed)
        entries = []
        for value, mute, delta, low, high in moving:
            change = through(fixed + delta) - start
            touched = np.flatnonzero(np.abs(change).max(axis=1) > 1e-7)
            if len(touched):
                entries.append(dict(value=value, mute=mute, low=low, high=high, vertices=self.arrays.integers(touched),
                                    offsets=self.arrays.floats(change[touched])))
        return entries, start

    # -------------------------------------------------------------- meshes

    def export(self, obj, hide, groups):
        """Describe one object. groups gives the texture slot of each material slot."""
        if obj.type != "MESH":
            data = bpy.data.meshes.new_from_object(obj.evaluated_get(bpy.context.evaluated_depsgraph_get()))
            stand = bpy.data.objects.new(obj.name, data)
            stand.matrix_world = obj.matrix_world
            probe, modifiers, source = Probe(stand, data), [], stand
        else:
            source = obj
            probe = Probe(obj)
            modifiers = [m for m in obj.modifiers if m.show_viewport]
        deforming = lambda m: m.type == "LATTICE" and m.object or m.type == "ARMATURE" and m.object == self.arm
        for m in modifiers:
            if m.type == "ARMATURE" and m.object and m.object != self.arm:
                self.warnings.add("Meshes only follow the armature they are imported with.")
        first = next((i for i, m in enumerate(modifiers) if deforming(m)), len(modifiers))
        prefix = [m.name for m in modifiers[:first] if m.type != "ARMATURE"]
        probe.enable(prefix)
        through = probe.points if prefix else (lambda p: p)
        keys, base = self.keys(obj, obj.data.shape_keys if obj.type == "MESH" else None, coordinates(probe.obj.data),
                               through, [v.groups for v in obj.data.vertices] if obj.type == "MESH" else [])
        mesh = probe.mesh()
        entry = dict(name=obj.name, object=self.graph.add_object(obj), hide=hide, keys=keys, base=self.arrays.floats(base), steps=[])
        steps, rest = entry["steps"], base
        planes = []
        index = first
        while index < len(modifiers):
            m = modifiers[index]
            if deforming(m):
                mask = group_mask(source, mesh, m.vertex_group, getattr(m, "invert_vertex_group", False))
                step = dict(type=m.type.lower(), strength=getattr(m, "strength", 1.))
                if mask is not None:
                    step["mask"] = self.arrays.floats(mask)
                if m.type == "ARMATURE":
                    allowed = {g.index: self.allowed[g.name] for g in source.vertex_groups if g.name in self.allowed}
                    if m.use_bone_envelopes:
                        self.warnings.add("Bone envelopes are not evaluated, only vertex groups.")
                    offsets, bones, weights = vertex_weights(mesh, source.vertex_groups, allowed if m.use_vertex_groups else {})
                    step.update(volume=m.use_deform_preserve_volume, offsets=self.arrays.integers(offsets),
                                bones=self.arrays.integers(bones), weights=self.arrays.floats(weights))
                else:
                    step["lattice"] = self.lattice(m.object)
                steps.append(step)
                index += 1
                continue
            if m.type == "UV_PROJECT":
                planes.append((m, len(steps), rest))
            # Everything up to the next deforming modifier is one step
            run = [m]
            while index + len(run) < len(modifiers) and not deforming(modifiers[index + len(run)]) \
                    and modifiers[index + len(run)].type != "UV_PROJECT":
                run.append(modifiers[index + len(run)])
            index += len(run)
            test = Probe(source, mesh)
            test.enable([x.name for x in run])
            result = test.points(rest)
            following = test.mesh()
            if len(result) != len(rest) or np.abs(result - rest).max() > 1e-6:
                linear = linear_step(test, rest, result) if len(rest) <= 20000 and not any(
                    x.type in {"BEVEL", "SOLIDIFY", "NODES", "BOOLEAN", "REMESH", "DECIMATE", "ARRAY"} for x in run) else None
                if linear:
                    steps.append(dict(type="blend", offsets=self.arrays.integers(linear[0]), vertices=self.arrays.integers(linear[1]),
                                      weights=self.arrays.floats(linear[2])))
                else:
                    corners, places = bound_step(test, rest, result)
                    steps.append(dict(type="attach", corners=self.arrays.integers(corners), places=self.arrays.floats(places)))
                    if any(x.type not in {"BEVEL", "SOLIDIFY", "SUBSURF", "NODES", "MULTIRES", *SURFACE_ONLY} for x in run):
                        self.warnings.add("Some modifiers after the armature follow the surface instead of being evaluated again.")
                rest = result
            test.remove()
            mesh = following
        self.surface(entry, mesh, rest, groups, planes)
        entry["triangles"] = len(mesh.loop_triangles)
        probe.remove()
        return entry

    def surface(self, entry, mesh, rest, groups, planes):
        mesh.calc_loop_triangles()
        loops, count = len(mesh.loops), len(mesh.loop_triangles)
        corner_vertex = np.empty(loops, np.int32)
        mesh.loops.foreach_get("vertex_index", corner_vertex)
        uvs = self.shader_uvs(mesh)
        uvs = np.asarray(uvs, np.float64) if len(uvs) else np.zeros((loops, 2))
        normals = np.zeros(loops * 3, np.float32)
        if hasattr(mesh, "corner_normals"):
            mesh.corner_normals.foreach_get("vector", normals)
        else:
            mesh.calc_normals_split()
            mesh.loops.foreach_get("normal", normals)
        normals = normals.reshape(-1, 3)
        triangles, materials = np.empty(count * 3, np.int32), np.empty(count, np.int32)
        mesh.loop_triangles.foreach_get("loops", triangles)
        mesh.loop_triangles.foreach_get("material_index", materials)
        # A moving projector keeps the texture still while the surface moves
        projected, limits = np.zeros(loops, bool), np.zeros((loops, 4))
        for modifier, step, points in planes:
            projector = next((p.object for p in modifier.projectors if p.object), None)
            if not projector or len(points) != len(rest) or not mesh.uv_layers.get(modifier.uv_layer):
                continue
            base = transformed(projector.matrix_world.inverted() @ bpy.data.objects[entry["name"]].matrix_world, points)
            layer = np.empty(loops * 2, np.float32)
            mesh.uv_layers[modifier.uv_layer].data.foreach_get("uv", layer)
            layer = layer.reshape(-1, 2)
            plane = projection_plane(layer, base[corner_vertex]) if loops else None
            if plane is not None:
                # Materials may keep the coordinates inside a part of the texture
                data = mesh.uv_layers[modifier.uv_layer].data
                ends = []
                for far in (-1000, 1000):
                    data.foreach_set("uv", (layer + far).ravel())
                    found = np.asarray(self.shader_uvs(mesh), np.float64)
                    ends.append(np.where(np.abs(found) > 500, far, found))
                data.foreach_set("uv", layer.ravel())
                limits = np.hstack(ends)
                projected = (np.abs(np.clip(layer, *ends) - uvs).max(axis=1) < 1e-4) & (ends[1] - ends[0] > 1e-4).any(axis=1)
                entry["projection"] = dict(object=self.graph.add_object(projector), step=step, u=plane[:, 0].tolist(), v=plane[:, 1].tolist())
            else:
                self.warnings.add("A texture projection is kept as it is at rest.")
        # Corners that look alike share one vertex, and corners around a smooth point one normal
        _, shading = np.unique(np.c_[corner_vertex, np.rint(normals * 500)], axis=0, return_inverse=True)
        shading = shading.ravel()
        nodes, first, inverse = np.unique(np.c_[corner_vertex, shading, np.rint(uvs * 1e5), projected, np.rint(limits * 1e4)], axis=0, return_index=True, return_inverse=True)
        inverse = inverse.ravel()
        entry.update(nodes=self.arrays.integers(corner_vertex[first]), shading=self.arrays.integers(shading[first]),
                     normals=self.arrays.floats(normals[first]), uvs=self.arrays.floats(uvs[first] * (1, -1) + (0, 1)))
        if "projection" in entry:
            entry["projection"]["nodes"] = self.arrays.integers(np.flatnonzero(projected[first]))
            entry["projection"]["limits"] = self.arrays.floats(limits[first][projected[first]])
        corners = inverse[triangles].reshape(-1, 3)
        entry["parts"] = []
        for slot in np.unique(materials) if count else ():
            entry["parts"].append([groups.get(int(slot), groups.get(0, 0)), self.arrays.integers(corners[materials == slot])])
