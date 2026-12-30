"""Load the original Blender rig as a transient Mine-imator runtime model.

Run with Blender 4.2+ in background mode:
  blender --background ice_cube.blend --python blend_import.py -- output_dir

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
from mathutils import Matrix


# Mine-imator models use Y-up and Minecraft pixel units (16 units per Blender unit).
BLENDER_TO_MINEIMATOR = Matrix(((1, 0, 0), (0, 0, 1), (0, -1, 0)))
MODEL_UNITS_PER_BLENDER_UNIT = 16.0

# Default mesh choices from the .blend. The source file keeps several
# alternatives and graybox meshes in the same scene; only one hand style and
# the non-graybox base model belong in the default built-in variant.
DEFAULT_MESHES = {
    "Head", "Hat Layer", "Hat Layer Extrude", "Head Extrude",
    "Body", "Body Outer",
    "Left Arm 4x4", "Left Arm 4x4 Outer",
    "Right Arm 4x4", "Right Arm 4x4 Outer",
    "Left Leg", "Left Leg Outer", "Right Leg", "Right Leg Outer",
}


def args_after_separator():
    if "--" not in sys.argv:
        raise SystemExit("Expected output directory after --")
    return Path(sys.argv[sys.argv.index("--") + 1]).resolve()


def round_vec(values):
    return [round(float(value), 6) for value in values]


def convert_position(value):
    converted = BLENDER_TO_MINEIMATOR @ value
    return converted * MODEL_UNITS_PER_BLENDER_UNIT


def convert_normal(value):
    return (BLENDER_TO_MINEIMATOR @ value).normalized()


def color_to_hex(color):
    # Blender stores shader colors in linear space; Mine-imator's color values
    # are sRGB hex strings.
    def srgb(value):
        value = max(0.0, min(1.0, float(value)))
        return 12.92 * value if value <= 0.0031308 else 1.055 * value ** (1 / 2.4) - 0.055
    return "".join(f"{round(srgb(channel) * 255):02X}" for channel in color[:3])


def material_image(material):
    if material is None or not material.use_nodes:
        return None
    for node in material.node_tree.nodes:
        if node.type == "TEX_IMAGE" and node.image is not None:
            return node.image
    return None


def safe_asset_name(name):
    cleaned = "".join(character if character.isalnum() or character in "-_" else "_" for character in name)
    return f"ice_cube_{cleaned}.png"


def candidate_bones(object_name, armature):
    name = object_name.lower()
    if "body" in name:
        tokens = ("body", "waist", "hip")
        reject = ("scale", "pole", "tweak", "correction", "ik target")
    elif "left arm" in name:
        tokens = ("left arm", "left finger")
        reject = ("scale", "pole", "tweak", "correction", "ik target", "stretch")
    elif "right arm" in name:
        tokens = ("right arm", "right finger")
        reject = ("scale", "pole", "tweak", "correction", "ik target", "stretch")
    elif "left leg" in name:
        tokens = ("left leg",)
        reject = ("scale", "pole", "tweak", "correction", "ik target", "stretch")
    elif "right leg" in name:
        tokens = ("right leg",)
        reject = ("scale", "pole", "tweak", "correction", "ik target", "stretch")
    else:
        tokens = ("head", "jaw", "eye", "mouth", "eyebrow", "tongue", "teeth")
        reject = ("pole", "tweak", "correction", "ik target")
    return [
        bone for bone in armature.data.bones
        if any(token in bone.name.lower() for token in tokens)
        and not any(token in bone.name.lower() for token in reject)
    ]


def nearest_bone(point, object_name, armature):
    bones = candidate_bones(object_name, armature)
    if not bones:
        return "Head"
    best_name, best_distance = bones[0].name, float("inf")
    for bone in bones:
        pose_bone = armature.pose.bones[bone.name]
        start = armature.matrix_world @ pose_bone.head
        end = armature.matrix_world @ pose_bone.tail
        segment = end - start
        factor = max(0.0, min(1.0, (point - start).dot(segment) / max(segment.length_squared, 1e-12)))
        distance = (point - (start + segment * factor)).length_squared
        if distance < best_distance:
            best_name, best_distance = bone.name, distance
    return best_name


def main():
    output_dir = args_after_separator()
    output_dir.mkdir(parents=True, exist_ok=True)
    armature = next((obj for obj in bpy.data.objects if obj.type == "ARMATURE" and obj.name == "Ice Cube"), None)
    if armature is None:
        raise RuntimeError("Could not find the 'Ice Cube' armature")

    # The rig places several deform bones with constraints. Export its evaluated
    # default pose instead of raw rest matrices so detached Blender control bones
    # line up when represented by Mine-imator's ordinary parent transforms.
    armature.data.pose_position = "POSE"
    # Blender's .blend uses viewport-only Weld modifiers with an intentionally
    # huge threshold to suppress high-detail geometry. Bake the render state,
    # where these modifiers are disabled, and choose only the default model
    # objects above.
    for source in bpy.context.view_layer.objects:
        if source.type != "MESH":
            continue
        selected = source.name in DEFAULT_MESHES
        source.hide_viewport = not selected
        source.hide_render = not selected
        source.hide_set(not selected)
        for modifier in source.modifiers:
            modifier.show_viewport = modifier.show_render
    bpy.context.view_layer.update()
    depsgraph = bpy.context.evaluated_depsgraph_get()
    deform_bones = {bone.name: bone for bone in armature.data.bones if bone.use_deform}
    vertices_by_bone_material = defaultdict(list)
    material_assets = {}
    asset_files = set()
    mesh_count = 0
    skipped_triangles = 0

    for source in bpy.context.view_layer.objects:
        if source.type != "MESH" or source.name not in DEFAULT_MESHES:
            continue
        is_armature_mesh = any(mod.type == "ARMATURE" and mod.object == armature for mod in source.modifiers)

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
                if is_armature_mesh:
                    for vertex_index in triangle.vertices:
                        vertex = mesh.vertices[vertex_index]
                        for group in vertex.groups:
                            if group.group < len(source.vertex_groups):
                                name = source.vertex_groups[group.group].name
                                if name in deform_bones:
                                    score[name] += group.weight
                if score:
                    bone_name = max(score, key=score.get)
                else:
                    center = sum((mesh.vertices[vi].co for vi in triangle.vertices), start=mesh.vertices[triangle.vertices[0]].co * 0.0) / 3.0
                    center = evaluated.matrix_world @ center
                    bone_name = nearest_bone(center, source.name, armature)
                material = mesh.materials[triangle.material_index] if triangle.material_index < len(mesh.materials) else None
                material_name = material.name if material is not None else "Default"
                asset_key = (source.name, material_name)
                if asset_key not in material_assets:
                    image = material_image(material)
                    if image is not None:
                        texture_name = safe_asset_name(image.name)
                        if texture_name not in asset_files:
                            image_copy = image.copy()
                            image_copy.filepath_raw = str(output_dir / texture_name)
                            image_copy.file_format = "PNG"
                            image_copy.save()
                            bpy.data.images.remove(image_copy)
                            asset_files.add(texture_name)
                        material_assets[asset_key] = {
                            "texture": texture_name,
                            "texture_size": [int(image.size[0]), int(image.size[1])],
                            "color": color_to_hex(material.diffuse_color),
                            "alpha": float(material.diffuse_color[3]),
                        }
                    else:
                        material_assets[asset_key] = {
                            "color": color_to_hex(material.diffuse_color) if material is not None else "FFFFFF",
                            "alpha": float(material.diffuse_color[3]) if material is not None else 1.0,
                        }
                bone_matrix = armature.matrix_world @ armature.pose.bones[bone_name].matrix
                bone_inverse = bone_matrix.inverted_safe()
                # Convert the evaluated world-space normal back into the
                # bone-local space. The inverse-transpose is used in the
                # opposite direction when transforming normals to world.
                bone_normal_matrix = bone_matrix.to_3x3().transposed()
                object_normal_matrix = evaluated.matrix_world.to_3x3()
                for loop_index in triangle.loops:
                    loop = mesh.loops[loop_index]
                    world_pos = evaluated.matrix_world @ mesh.vertices[loop.vertex_index].co
                    local_pos = bone_inverse @ world_pos
                    source_normal = mesh.corner_normals[loop_index].vector
                    world_normal = object_normal_matrix @ source_normal
                    local_normal = convert_normal((bone_normal_matrix @ world_normal).normalized())
                    local_pos = convert_position(local_pos)
                    uv = uv_layer[loop_index].uv if uv_layer else (0.0, 0.0)
                    vertices_by_bone_material[(bone_name, source.name, material_name)].append([
                        *round_vec(local_pos), *round_vec(local_normal), round(float(uv[0]), 6), round(1.0 - float(uv[1]), 6)
                    ])
        finally:
            evaluated.to_mesh_clear()

    child_lists = defaultdict(list)
    for bone in armature.data.bones:
        if bone.parent:
            child_lists[bone.parent.name].append(bone)

    def mineimator_world_matrix(pose_bone):
        # Mine-imator composes a child as child_matrix * parent_matrix.
        # Convert the Blender armature-space world matrix into the same axis
        # system and pixel units before solving a local matrix for that order.
        world = armature.matrix_world @ pose_bone.matrix
        rotation = BLENDER_TO_MINEIMATOR @ world.to_3x3() @ BLENDER_TO_MINEIMATOR.inverted()
        position = convert_position(world.translation)
        return Matrix.LocRotScale(position, rotation.to_quaternion(), world.to_scale())

    def make_part(bone, parent_world=None):
        pose_bone = armature.pose.bones[bone.name]
        world = mineimator_world_matrix(pose_bone)
        # model_file_matrix_map_add_part composes local * parent. Solve the
        # local transform so that this product still equals Blender's world
        # pose, keeping the entire hierarchy positionally faithful.
        local = world if parent_world is None else world @ parent_world.inverted_safe()
        position, rotation, scale = local.decompose()
        # matrix_build in Mine-imator composes a transposed Z-X-Y rotation.
        # Encode the matching angles so its runtime part matrix reproduces the
        # evaluated Blender pose instead of using Blender's default XYZ order.
        euler = rotation.to_matrix().transposed().to_euler("YXZ")
        part = {
            "name": bone.name,
            # local already uses Mine-imator axes and pixel units.
            "position": round_vec(position),
            "rotation": round_vec([math.degrees(value) for value in euler]),
            "scale": round_vec(scale),
            "locked": False,
            "parts": [],
        }
        shapes = []
        for (bone_name, object_name, material_name), data in vertices_by_bone_material.items():
            if bone_name != bone.name or not data:
                continue
            mins = [min(vertex[i] for vertex in data) for i in range(3)]
            maxs = [max(vertex[i] for vertex in data) for i in range(3)]
            shape = {
                "type": "mesh",
                "from": round_vec(mins),
                "to": round_vec(maxs),
                "uv": [0, 0],
                "bend": False,
                "vertices": data,
                "color_inherit": False,
                "description": object_name,
            }
            material_data = material_assets[(object_name, material_name)]
            if "texture" in material_data:
                shape["texture"] = material_data["texture"]
                shape["texture_size"] = material_data["texture_size"]
            shape["color_blend"] = material_data["color"]
            shape["color_alpha"] = material_data["alpha"]
            shapes.append(shape)
        if shapes:
            part["shapes"] = shapes
        part["parts"] = [make_part(child, world) for child in child_lists[bone.name]]
        if not part["parts"]:
            del part["parts"]
        return part

    default_texture_path = Path(bpy.path.abspath("//ice_cube_default.png"))
    if default_texture_path.exists():
        shutil.copy2(default_texture_path, output_dir / default_texture_path.name)
        asset_files.add(default_texture_path.name)
    texture_name = "ice_cube_default.png"
    texture_size = [64, 64]

    roots = [bone for bone in armature.data.bones if bone.parent is None]
    model = {
        "name": "Ice Cube Rig",
        "description": "Ice Cube Blender rig, loaded from its original .blend source",
        "texture": texture_name,
        "texture_size": texture_size,
        "assets": sorted(asset_files),
        "scale": [1, 1, 1],
        "parts": [make_part(bone) for bone in roots],
    }
    output_path = output_dir / "model.json"
    output_path.write_text(json.dumps(model, separators=(",", ":")), encoding="utf-8")
    print(json.dumps({
        "output": str(output_path),
        "texture": str(output_dir / texture_name),
        "armature_bones": len(armature.data.bones),
        "deform_bones": len(deform_bones),
        "meshes": mesh_count,
        "weighted_triangles_exported": sum(len(data) for data in vertices_by_bone_material.values()) // 3,
        "unweighted_triangles_skipped": skipped_triangles,
        "size_bytes": output_path.stat().st_size,
    }, indent=2))


if __name__ == "__main__":
    main()
