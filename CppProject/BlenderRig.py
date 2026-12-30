"""Executed only by Blender in background mode."""
import bpy
import json
import sys
import struct
import uuid
from pathlib import Path
from mathutils import Matrix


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
                type="cube", temp=template, has_temp=True, animated=True,
                tree_extend=True, scale_resize=False, default_values={}, keyframes={"0": {}},
                inherit=dict(position=True, rotation=True, scale=True, rot_point=False),
                rig_rest=json.dumps(flat(convert(rest)), allow_nan=False))


def cages(obj, arm):
    for mod in obj.modifiers:
        if mod.type == "LATTICE" and mod.object and mod.show_viewport:
            lat = mod.object
            if any(m.type == "ARMATURE" and m.object == arm for m in lat.modifiers):
                yield lat


def cage_sampler(obj, lat, indices):
    """Project cage weights onto mesh vertices in undeformed lattice space."""
    from itertools import product
    from math import floor
    grid = lat.data
    dims = grid.points_u, grid.points_v, grid.points_w
    modes = grid.interpolation_type_u, grid.interpolation_type_v, grid.interpolation_type_w
    start, end = grid.points[0].co.copy(), grid.points[-1].co.copy()
    transform = lat.matrix_world.inverted() @ obj.matrix_world
    groups = {g.index: indices[g.name] for g in lat.vertex_groups if g.name in indices}
    table = []
    for point in grid.points:
        entries = [(groups[g.group], g.weight) for g in point.groups if g.group in groups and g.weight > 0]
        total = sum(w for _, w in entries)
        table.append([(i, w/total) for i,w in entries])

    def axis(x, n, mode):
        i = floor(x)
        t = x-i
        if mode == 'KEY_BSPLINE':
            coeff = [(1-t)**3/6, (4-6*t*t+3*t**3)/6, (1+3*t+3*t*t-3*t**3)/6, t**3/6]
            i -= 1
        else:
            coeff = [1-t, t]
        return [(max(0,min(n-1,i+j)), w) for j,w in enumerate(coeff) if w>0]

    def sample(co):
        p = transform @ co
        coords = [(p[k]-start[k])*(dims[k]-1)/(end[k]-start[k]) if end[k]!=start[k] else 0 for k in range(3)]
        result = {}
        for (x,a),(y,b),(z,c) in product(*(axis(*v) for v in zip(coords,dims,modes))):
            for i,w in table[x+dims[0]*(y+dims[1]*z)]:
                result[i] = result.get(i,0) + a*b*c*w
        return list(result.items())
    return sample


def associated_meshes(scene, arm, warnings):
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in scene.objects:
        if obj.type != "MESH" or obj.hide_render or not obj.visible_get():
            continue
        direct = obj.find_armature()
        rigid = obj.parent == arm and obj.parent_type == "BONE"
        # Ice Cube stores the extrusion source meshes above the rendered head
        if ("left_arm_ik" in arm and "right_leg_ik" in arm and
                obj.name in {"Head Extrude", "Hat Layer Extrude"} and
                any(scene.objects.get(name) and scene.objects[name].visible_get()
                    for name in ("Head Faceless", "Head"))):
            warnings.add("Ice Cube head extrusion helpers were excluded.")
            continue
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



def mesh_data(obj, arm, indices, stream, keep_materials, textures, used):
    mesh = obj.data
    mesh.calc_loop_triangles()
    if hasattr(mesh, "calc_normals_split"):
        mesh.calc_normals_split()
    relative = arm.matrix_world.inverted() @ obj.matrix_world
    normals = relative.to_3x3().inverted().transposed()
    groups = {g.index: indices[g.name] for g in obj.vertex_groups if g.name in indices}
    uv = mesh.uv_layers.active
    materials = []
    for slot in (obj.material_slots if keep_materials else []):
        mat = slot.material
        images = [bpy.path.abspath(n.image.filepath) for n in mat.node_tree.nodes
                  if n.type == "TEX_IMAGE" and n.image] if textures and mat and mat.use_nodes else []
        materials.append(dict(name=slot.name, images=images))
    samples = [cage_sampler(obj, lat, indices) for lat in cages(obj, arm)]
    rigid = indices.get(obj.parent_bone) if obj.parent == arm and obj.parent_type == "BONE" else None
    cache = {}
    for vertex in mesh.vertices:
        weights = [(groups[g.group],g.weight) for g in vertex.groups if g.group in groups and g.weight>0]
        if not weights and rigid is not None:
            weights = [(rigid,1)]
        for sample in samples:
            if not weights:
                weights = sample(vertex.co)
        cache[vertex.index] = weights
    faces = []
    for tri in mesh.loop_triangles:
        faces.append(tri.material_index)
        for i in tri.loops:
            loop = mesh.loops[i]
            vertex = mesh.vertices[loop.vertex_index]
            pos = (relative @ vertex.co) * 16
            normal = (normals @ loop.normal).normalized()
            u, v = uv.data[i].uv if uv else (0, 0)
            weights = cache[vertex.index]
            total = sum(w for _, w in weights)
            stream.write(struct.pack("<8fI", *pos, *normal, u, 1-v, len(weights)))
            for bone, weight in weights:
                used.add(bone)
                stream.write(struct.pack("<If", bone, weight/total))
    return dict(name=obj.name, transform=flat(convert(relative)), materials=materials,
                triangles=len(faces), material_indices=faces)


def wire_control(pose):
    """Store the controller mesh as pairs of bone-local endpoints."""
    shape = pose.custom_shape
    if not shape or shape.type != "MESH" or len(shape.data.edges) > 1024:
        return []
    size = pose.bone.length if pose.use_custom_shape_bone_size else 1
    matrix = Matrix.LocRotScale(pose.custom_shape_translation * size,
                                pose.custom_shape_rotation_euler,
                                pose.custom_shape_scale_xyz * size)
    if pose.custom_shape_transform:
        matrix = pose.bone.matrix_local.inverted() @ pose.custom_shape_transform.bone.matrix_local @ matrix
    points = [tuple(round(v*16,5) for v in matrix @ vert.co) for vert in shape.data.vertices]
    return [v for edge in shape.data.edges for i in edge.vertices for v in points[i]]


def control_profile(arm, bones, tracks, used):
    index = {b.name:i for i,b in enumerate(bones)}
    chains = []
    visible = set()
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
        chains.append(dict(tip=index.get(prefix+" Tweak 6",-1), upper=upper, lower=lower, target=target, pole=pole, end=end,
                           twist=twist, base=base, root=index["Root"], roll=roll,
                           ik=bool(arm[key]), spline=spline))
        visible.update([upper,lower,target,pole,end,twist,roll])
    for i,b in enumerate(bones):
        pose = arm.pose.bones[b.name]
        show = not b.hide and (not b.collections or any(c.is_visible_effectively for c in b.collections))
        if chains:
            show = i in visible or b.name in {"Head","Root","Body","Body Top Bend","Waist",
                                              "Hip","Left Shoulder","Right Shoulder","Head Squish"}
        if show:
            points = wire_control(pose)
            if points:
                tracks[i]["rig_wire"] = points
                tracks[i]["rig_color"] = (0xff9944 if b.name.startswith("Left ") else
                                          0x5050ff if b.name.startswith("Right ") else 0x55dc86)
        if chains or used:
            tracks[i]["rig_control"] = not ("rig_wire" in tracks[i] or (not chains and i in used))
    return dict(chains=chains, head=index.get("Head",-1), squish=index.get("Head Squish",-1),
                chest=index.get("Body Top Bend",-1), torso=index.get("Body Bendy",-1))



def export(folder, meshes=True, materials=True, textures=True, hierarchy=True, transforms=True):
    scene = bpy.context.scene
    arms = [o for o in scene.objects if o.type == "ARMATURE" and o.data.bones]
    if not arms:
        raise ValueError("No armature with bones in the active scene")
    for arm in arms:
        arm.data.pose_position = "REST"
    bpy.context.view_layer.update()
    templates, resources = [], []
    tracks = []
    warnings = set()
    for number, arm in enumerate(arms):
        template = uid()
        used = set()
        skin = None
        root = timeline(arm.name, "root", number, template, arm.matrix_world if transforms else Matrix.Identity(4))
        root["rig_index"] = -1
        tracks.append(root)
        bones = list(arm.data.bones)
        ids = {b.name: uid() for b in bones}
        indices = {}
        metadata = []
        with (folder / f"{number}.bin").open("wb") as stream:
            stream.write(struct.pack("<4sI", b"MIR1", len(bones)))
            for i, b in enumerate(bones):
                rest = b.matrix_local
                local = b.parent.matrix_local.inverted() @ rest if hierarchy and b.parent else rest
                parent = ids[b.parent.name] if hierarchy and b.parent else root["id"]
                track = timeline(b.name, parent, -1, template, local)
                track.update(id=ids[b.name], rig_index=i, rig_length=b.length*16)
                tracks.append(track)
                if b.use_deform:
                    indices[b.name] = i
                metadata.append(dict(name=b.name, head=list(b.head_local), tail=list(b.tail_local),
                                     roll=bpy.types.Bone.AxisRollFromMatrix(rest.to_3x3())[1],
                                     connected=b.use_connect, hidden=b.hide, deform=b.use_deform))
                stream.write(struct.pack("<16f", *flat(convert(rest).inverted())))
            associated = []
            if meshes:
                for obj in associated_meshes(scene, arm, warnings):
                    if any(cages(obj,arm)):
                        warnings.add("Lattice weights are projected to bones. Spline constraints and corrective cages are approximated.")
                    image = diffuse_image(obj) if materials and textures else None
                    if image:
                        if skin and skin != image:
                            warnings.add("Only one diffuse texture per armature is supported.")
                        else:
                            skin = image
                    if any(m.type != "ARMATURE" or m.use_deform_preserve_volume or
                           m.use_bone_envelopes or m.vertex_group for m in obj.modifiers):
                        warnings.add("Modifiers, masks, envelopes and preserve volume are not evaluated.")
                    if obj.data.shape_keys:
                        warnings.add("Only base geometry is imported for shape keys.")
                    associated.append(mesh_data(obj, arm, indices, stream, materials, textures, used))
                    if obj.material_slots and not image:
                        warnings.add("Procedural materials use native shape shading.")
            if arm.animation_data or any(p.constraints for p in arm.pose.bones):
                warnings.add("Actions and constraints are omitted. Bones start at rest.")
            profile = control_profile(arm, bones, tracks[-len(bones):], used) if hierarchy else {}
            root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, meshes=associated, controls=profile),
                                              ensure_ascii=False, allow_nan=False)
        tex = "null"
        if skin:
            tex = uid()
            filename = "rig_" + tex + ".png"
            save_skin(skin, folder / filename)
            resources.append(dict(id=tex,type="texture",filename=filename))
        templates.append(dict(id=template, type="cube", name=arm.name, shape=dict(
            tex=tex, tex_material="null", tex_normal="null", closed=True,
            tex_hrepeat=1, tex_vrepeat=1, detail=32)))
    package = dict(format=38, rig_version=1, timelines=tracks, warnings=sorted(warnings),
                   templates=templates, resources=resources)
    (folder / "rig.json").write_text(json.dumps(package, ensure_ascii=False, allow_nan=False), "utf8")


if __name__ == "__main__":
    folder, mode = sys.argv[sys.argv.index("--")+1:]
    try:
        export(Path(folder), *(flag == "1" for flag in mode.split(",")))
    except Exception as exc:
        Path(folder, "error.txt").write_text(str(exc), "utf8")
        raise
