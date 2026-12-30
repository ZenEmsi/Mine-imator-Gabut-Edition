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


def mesh_data(obj, arm, indices, stream, keep_materials, textures):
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
    faces = []
    for tri in mesh.loop_triangles:
        faces.append(tri.material_index)
        for i in tri.loops:
            loop = mesh.loops[i]
            vertex = mesh.vertices[loop.vertex_index]
            pos = (relative @ vertex.co) * 16
            normal = (normals @ loop.normal).normalized()
            u, v = uv.data[i].uv if uv else (0, 0)
            weights = [(groups[g.group], g.weight) for g in vertex.groups
                       if g.group in groups and g.weight > 0]
            total = sum(w for _, w in weights)
            stream.write(struct.pack("<8fI", *pos, *normal, u, 1-v, len(weights)))
            for bone, weight in weights:
                stream.write(struct.pack("<If", bone, weight/total))
    return dict(name=obj.name, transform=flat(convert(relative)), materials=materials,
                triangles=len(faces), material_indices=faces)


def export(folder, meshes=True, materials=True, textures=True, hierarchy=True, transforms=True):
    scene = bpy.context.scene
    arms = [o for o in scene.objects if o.type == "ARMATURE" and o.data.bones]
    if not arms:
        raise ValueError("No armature with bones in the active scene")
    for arm in arms:
        arm.data.pose_position = "REST"
    bpy.context.view_layer.update()
    template = uid()
    tracks = []
    warnings = set()
    for number, arm in enumerate(arms):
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
                for obj in scene.objects:
                    if obj.type != "MESH" or obj.find_armature() != arm:
                        continue
                    if any(m.type != "ARMATURE" or m.use_deform_preserve_volume or
                           m.use_bone_envelopes or m.vertex_group for m in obj.modifiers):
                        warnings.add("Modifiers, masks, envelopes and preserve volume are not evaluated.")
                    if obj.data.shape_keys:
                        warnings.add("Only base geometry is imported for shape keys.")
                    associated.append(mesh_data(obj, arm, indices, stream, materials, textures))
                    if obj.material_slots:
                        warnings.add("Shading uses the native shape material.")
            if arm.animation_data or any(p.constraints for p in arm.pose.bones):
                warnings.add("Actions and constraints are omitted. Bones start at rest.")
            root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, meshes=associated),
                                              ensure_ascii=False, allow_nan=False)
    package = dict(format=38, rig_version=1, timelines=tracks, warnings=sorted(warnings),
                   templates=[dict(id=template, type="cube", name="Blender Rig", shape=dict(
                       tex="null", tex_material="null", tex_normal="null", closed=True,
                       tex_hrepeat=1, tex_vrepeat=1, detail=32))])
    (folder / "rig.json").write_text(json.dumps(package, ensure_ascii=False, allow_nan=False), "utf8")


if __name__ == "__main__":
    folder, mode = sys.argv[sys.argv.index("--")+1:]
    try:
        export(Path(folder), *(flag == "1" for flag in mode.split(",")))
    except Exception as exc:
        Path(folder, "error.txt").write_text(str(exc), "utf8")
        raise
