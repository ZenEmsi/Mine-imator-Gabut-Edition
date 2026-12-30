"""Export evaluated Blender poses and sampled geometry for Phase F comparisons.

Run with Blender background mode and pass addon directory, source blend, and
output JSON path after `--`.
"""
import bpy
import importlib.util
import json
import sys
import types
from pathlib import Path

args = sys.argv[sys.argv.index("--") + 1:]
addon_dir, blend_file, output_file = map(Path, args)
extension_storage = Path(output_file).parent / "icecube_reference_extension"
bpy.utils.extension_path_user = lambda package, path="", create=False: str(extension_storage / path)
bl_ext = types.ModuleType("bl_ext")
bl_ext.__path__ = []
user_default = types.ModuleType("bl_ext.user_default")
user_default.__path__ = [str(addon_dir.parent)]
sys.modules["bl_ext"] = bl_ext
sys.modules["bl_ext.user_default"] = user_default
module_name = "bl_ext.user_default.ice_cube_rig"
spec = importlib.util.spec_from_file_location(module_name, addon_dir / "__init__.py",
                                               submodule_search_locations=[str(addon_dir)])
ice_cube_rig = importlib.util.module_from_spec(spec)
sys.modules[module_name] = ice_cube_rig
spec.loader.exec_module(ice_cube_rig)
ice_cube_rig.register()
bpy.ops.wm.open_mainfile(filepath=str(blend_file), load_ui=False, use_scripts=False)
bpy.context.view_layer.update()

repo = Path(__file__).resolve().parents[1]
exporter = __import__("runpy").run_path(str(repo / "CppProject" / "BlenderRig.py"))
arm = next(obj for obj in bpy.context.scene.objects
           if obj.type == "ARMATURE" and obj.name == "Ice Cube")
scene = bpy.context.scene
scene.frame_set(0)
arm.data.pose_position = "POSE"
control_names = [bone.name for bone in arm.pose.bones if bone.custom_shape is not None]
base_pose = {name: (tuple(arm.pose.bones[name].location), arm.pose.bones[name].rotation_mode,
                    tuple(arm.pose.bones[name].rotation_euler), tuple(arm.pose.bones[name].rotation_quaternion),
                    tuple(arm.pose.bones[name].scale)) for name in control_names}
base_properties = {key: arm[key] for key in arm.keys()
                   if isinstance(arm[key], (bool, int, float, str))}

cases = [
    {"name": "rest", "controls": {}, "properties": {}},
    {"name": "left_arm_ik", "controls": {
        "Left Arm IK": {"location": [0.25, 0.15, 0.1]},
        "Left Arm IK Pole": {"location": [0.0, -0.25, 0.15]},
    }, "properties": {"left_arm_ik": 1.0}},
    {"name": "left_arm_fk", "controls": {
        "Left Arm Upper FK": {"rotation_euler": [0.28, -0.12, 0.18]},
        "Left Arm Lower FK": {"rotation_euler": [-0.1, 0.22, -0.32]},
    }, "properties": {"left_arm_ik": 0.0}},
    {"name": "face_blink_mouth", "controls": {
        "Left Eye Blink": {"location": [0.0, 0.11, 0.0]},
        "Mouth Control": {"location": [-0.1, -0.16, 0.0]},
    }, "properties": {}},
]


def flat_editor(matrix):
    return exporter["flat"](exporter["convert"](matrix))


def apply_case(case):
    for name, (location, mode, euler, quaternion, scale) in base_pose.items():
        bone = arm.pose.bones[name]
        bone.location = location
        bone.rotation_mode = mode
        bone.rotation_euler = euler
        bone.rotation_quaternion = quaternion
        bone.scale = scale
    for key, value in base_properties.items():
        arm[key] = value
    for name, values in case["controls"].items():
        bone = arm.pose.bones[name]
        if "location" in values:
            bone.location = values["location"]
        if "rotation_euler" in values:
            bone.rotation_mode = "XYZ"
            bone.rotation_euler = values["rotation_euler"]
    for key, value in case["properties"].items():
        arm[key] = value
    bpy.context.view_layer.update()
    graph = bpy.context.evaluated_depsgraph_get()
    evaluated_arm = arm.evaluated_get(graph)
    matrices = {bone.name: flat_editor(bone.matrix) for bone in evaluated_arm.pose.bones}
    warnings = set()
    geometry = []
    face_visibility = {}
    for name in ("Head", "Eyes", "Eyewhites", "Eyebrows", "Mouth Inside", "Teeth", "Tongue"):
        obj = scene.objects.get(name)
        face_visibility[name] = bool(obj and obj.visible_get())
    for obj in exporter["associated_meshes"](scene, arm, warnings):
        evaluated = obj.evaluated_get(graph)
        mesh = evaluated.to_mesh(preserve_all_data_layers=True, depsgraph=graph)
        try:
            count = len(mesh.vertices)
            sample = sorted(set(min(count - 1, (i * count) // min(128, count))
                                for i in range(min(128, count)))) if count else []
            relative = evaluated_arm.matrix_world.inverted() @ evaluated.matrix_world
            geometry.append({
                "name": obj.name,
                "vertex_count": count,
                "indices": sample,
                "positions": [list((relative @ mesh.vertices[i].co) * 16) for i in sample],
                "visibility": bool(obj.visible_get()),
            })
        finally:
            evaluated.to_mesh_clear()
    return {
        "name": case["name"],
        "inputs": {"controls": case["controls"], "properties": case["properties"]},
        "bone_matrices": matrices,
        "geometry_samples": geometry,
        "face_visibility": face_visibility,
    }


results = [apply_case(case) for case in cases]
output_file.parent.mkdir(parents=True, exist_ok=True)
output_file.write_text(json.dumps({"format": 1, "unit_scale": 16, "cases": results},
                                  separators=(",", ":")), encoding="utf8")
print(f"PASS Blender reference export: {len(results)} poses, {len(results[0]['bone_matrices'])} bones, "
      f"{sum(len(case['geometry_samples']) for case in results)} mesh samples")
