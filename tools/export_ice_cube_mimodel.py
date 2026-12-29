"""Export the Ice Cube Blender rig to a Mine-imator .mimodel mesh hierarchy.

Run with Blender 4.2+ in background mode:
  blender --background ice_cube.blend --python export_ice_cube_mimodel.py -- output_dir

Each evaluated triangle is assigned to its strongest deform bone. This preserves
all bone pivots and a practical posing hierarchy while avoiding a runtime GPU
skinning dependency. Vertices influenced by multiple bones use the dominant
bone, so this is rigid bone attachment rather than weighted skin deformation.
"""
import bpy
import json
import math
import shutil
import sys
from collections import defaultdict
from pathlib import Path


def args_after_separator():
    if "--" not in sys.argv:
        raise SystemExit("Expected output directory after --")
    return Path(sys.argv[sys.argv.index("--") + 1]).resolve()


def round_vec(values):
    return [round(float(value), 6) for value in values]


def main():
    output_dir = args_after_separator()
    output_dir.mkdir(parents=True, exist_ok=True)
    armature = next((obj for obj in bpy.data.objects if obj.type == "ARMATURE" and obj.name == "Ice Cube"), None)
    if armature is None:
        raise RuntimeError("Could not find the 'Ice Cube' armature")

    armature.data.pose_position = "REST"
    bpy.context.view_layer.update()
    depsgraph = bpy.context.evaluated_depsgraph_get()
    deform_bones = {bone.name: bone for bone in armature.data.bones if bone.use_deform}
    vertices_by_bone = defaultdict(list)
    mesh_count = 0
    skipped_triangles = 0

    for source in bpy.context.view_layer.objects:
        if source.type != "MESH":
            continue
        if not any(mod.type == "ARMATURE" and mod.object == armature for mod in source.modifiers):
            continue

        evaluated = source.evaluated_get(depsgraph)
        mesh = evaluated.to_mesh(preserve_all_data_layers=True, depsgraph=depsgraph)
        if mesh is None:
            continue
        try:
            mesh.calc_loop_triangles()
            uv_layer = mesh.uv_layers.active.data if mesh.uv_layers.active else None
            mesh_count += 1
            for triangle in mesh.loop_triangles:
                score = defaultdict(float)
                for vertex_index in triangle.vertices:
                    vertex = mesh.vertices[vertex_index]
                    for group in vertex.groups:
                        if group.group < len(source.vertex_groups):
                            name = source.vertex_groups[group.group].name
                            if name in deform_bones:
                                score[name] += group.weight
                if not score:
                    skipped_triangles += 1
                    continue
                bone_name = max(score, key=score.get)
                bone_matrix = armature.matrix_world @ deform_bones[bone_name].matrix_local
                bone_inverse = bone_matrix.inverted_safe()
                bone_normal_matrix = bone_matrix.to_3x3().inverted_safe().transposed()
                object_normal_matrix = evaluated.matrix_world.to_3x3()
                for loop_index in triangle.loops:
                    loop = mesh.loops[loop_index]
                    world_pos = evaluated.matrix_world @ mesh.vertices[loop.vertex_index].co
                    local_pos = bone_inverse @ world_pos
                    source_normal = mesh.corner_normals[loop_index].vector
                    world_normal = object_normal_matrix @ source_normal
                    local_normal = (bone_normal_matrix @ world_normal).normalized()
                    uv = uv_layer[loop_index].uv if uv_layer else (0.0, 0.0)
                    vertices_by_bone[bone_name].append([
                        *round_vec(local_pos), *round_vec(local_normal), *round_vec(uv)
                    ])
        finally:
            evaluated.to_mesh_clear()

    child_lists = defaultdict(list)
    for bone in armature.data.bones:
        if bone.parent:
            child_lists[bone.parent.name].append(bone)

    def make_part(bone):
        local = bone.matrix_local if bone.parent is None else bone.parent.matrix_local.inverted_safe() @ bone.matrix_local
        position, rotation, scale = local.decompose()
        euler = rotation.to_euler("XYZ")
        part = {
            "name": bone.name,
            "position": round_vec(position),
            "rotation": round_vec([math.degrees(value) for value in euler]),
            "scale": round_vec(scale),
            "locked": False,
            "parts": [],
        }
        links = {}
        pose_bone = armature.pose.bones.get(bone.name)
        if pose_bone:
            for constraint in pose_bone.constraints:
                target = getattr(constraint, "target", None)
                subtarget = getattr(constraint, "subtarget", "")
                if target != armature or not subtarget or constraint.influence < 0.999:
                    continue
                if constraint.type == "COPY_LOCATION":
                    links.setdefault("copy_pos_target", subtarget)
                elif constraint.type == "COPY_ROTATION":
                    links.setdefault("copy_rot_target", subtarget)
                elif constraint.type == "COPY_SCALE":
                    links.setdefault("copy_scale_target", subtarget)
                elif constraint.type == "COPY_TRANSFORMS":
                    links.setdefault("copy_pos_target", subtarget)
                    links.setdefault("copy_rot_target", subtarget)
                    links.setdefault("copy_scale_target", subtarget)
        part.update(links)
        data = vertices_by_bone.get(bone.name)
        if data:
            mins = [min(vertex[i] for vertex in data) for i in range(3)]
            maxs = [max(vertex[i] for vertex in data) for i in range(3)]
            part["shapes"] = [{
                "type": "mesh",
                "from": round_vec(mins),
                "to": round_vec(maxs),
                "uv": [0, 0],
                "bend": False,
                "vertices": data,
            }]
        part["parts"] = [make_part(child) for child in child_lists[bone.name]]
        if not part["parts"]:
            del part["parts"]
        return part

    image_path = Path(bpy.path.abspath("//ice_cube_default.png"))
    if not image_path.exists():
        raise RuntimeError("Could not locate ice_cube_default.png next to the .blend")
    image = bpy.data.images.load(str(image_path), check_existing=True)
    texture_size = [int(image.size[0]), int(image.size[1])]
    texture_name = "ice_cube_default.png"
    shutil.copy2(image_path, output_dir / texture_name)

    roots = [bone for bone in armature.data.bones if bone.parent is None]

    def root_group(bone):
        name = bone.name.lower()
        if any(token in name for token in ("arm", "finger", "wrist", "hand", "shoulder")):
            return "Arms and hands"
        if any(token in name for token in ("leg", "ankle", "foot", "toe")):
            return "Legs and feet"
        if any(token in name for token in ("head", "eye", "jaw", "mouth", "brow", "eyelid", "teeth", "tongue", "face")):
            return "Head and face"
        if any(token in name for token in ("body", "hip", "torso", "spine", "chest", "root_scale")):
            return "Body width"
        return "Other controls"

    grouped_roots = {name: [] for name in ("Body width", "Head and face", "Arms and hands", "Legs and feet", "Other controls")}
    for bone in roots:
        grouped_roots[root_group(bone)].append(make_part(bone))

    def control_part(name, children):
        return {
            "name": name,
            "position": [0, 0, 0],
            "rotation": [0, 0, 0],
            "scale": [1, 1, 1],
            "show_position": True,
            "parts": children,
        }

    body_controls = [control_part(name, children) for name, children in grouped_roots.items() if children]
    rig_controls = control_part("Ice Cube Controls", [control_part("Overall height and size", body_controls)])
    model = {
        "name": "Ice Cube Rig",
        "description": "Ice Cube rig with grouped scale controls and Mine-imator bone parts",
        "texture": texture_name,
        "texture_size": texture_size,
        "scale": [1, 1, 1],
        "parts": [rig_controls],
    }
    output_path = output_dir / "Ice Cube Rig.mimodel"
    output_path.write_text(json.dumps(model, separators=(",", ":")), encoding="utf-8")
    print(json.dumps({
        "output": str(output_path),
        "texture": str(output_dir / texture_name),
        "armature_bones": len(armature.data.bones),
        "deform_bones": len(deform_bones),
        "meshes": mesh_count,
        "weighted_triangles_exported": sum(len(data) for data in vertices_by_bone.values()) // 3,
        "unweighted_triangles_skipped": skipped_triangles,
        "size_bytes": output_path.stat().st_size,
    }, indent=2))


if __name__ == "__main__":
    main()
