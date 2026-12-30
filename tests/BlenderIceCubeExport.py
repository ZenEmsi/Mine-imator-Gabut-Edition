"""Export the original Ice Cube asset to verify source controller coverage.

Run in Blender background mode with two arguments after `--`:
the extracted add-on directory and its Assets/ice_cube.blend file.
"""
import bpy
import importlib.util
import json
import runpy
import sys
import tempfile
import types
from pathlib import Path

args = sys.argv[sys.argv.index("--") + 1:]
addon_dir, blend_file = map(Path, args)
extension_storage = Path(tempfile.gettempdir()) / "icecube_rig_extension_test"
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
assert ice_cube_rig.bl_info["version"] == (2, 1, 1)
assert hasattr(bpy.ops.ice_cube, "append_ice_cube"), "add-on operators did not register"
bpy.ops.wm.open_mainfile(filepath=str(blend_file), load_ui=False, use_scripts=False)
bpy.context.view_layer.update()

repo = Path(__file__).resolve().parents[1]
exporter = runpy.run_path(str(repo / "CppProject" / "BlenderRig.py"))
arms = [obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE" and obj.data.bones]
assert arms, "source project contains no armature"
for arm in arms:
    face_names = ("Head Faceless", "Head", "Eyewhites", "Eyes", "Eyebrows", "Mouth Inside", "Teeth", "Tongue")
    print(f"armature {arm.name}: face_rig={arm.get('face_rig')}; "
          f"named face objects={[(name, bpy.context.scene.objects.get(name) is not None) for name in face_names]}")
    if arm.name == "Ice Cube":
        for side in ("left", "right"):
            prop = side + "_arm_IK_parent"
            if prop in arm:
                enum_items = arm.bl_rna.properties[prop].enum_items
                print(f"  {prop}={arm[prop]!r}; options={[item.identifier for item in enum_items]}")
        for bone_name in ("Left Arm Upper IK Parent", "Left Arm Upper IK"):
            pose_bone = arm.pose.bones.get(bone_name)
            if pose_bone:
                print(f"  {bone_name} constraints={[(c.type, c.name, getattr(c, 'subtarget', '')) for c in pose_bone.constraints]}")
    warnings = set()
    associated = list(exporter["associated_meshes"](bpy.context.scene, arm, warnings))
    sources = exporter["face_sources"](arm)
    required = exporter["PANEL"] + exporter["BANDS"]
    missing = [name for name in required if name not in arm.data.bones]
    face_bones = ["Mouth", "Mouth Left", "Mouth Right", "Mouth Upper", "Mouth Lower"]
    face_bones += [side + part for side in ("Left ", "Right ") for part in ("Eye", "Eye Upper", "Eye Lower", "Iris", "Eyebrow")]
    missing_face = [name for name in face_bones if name not in arm.data.bones]
    bad_sources = [name for name, obj in sources.items() if not obj or obj.type != "MESH" or obj.find_armature() != arm]
    print(f"  face source set={bool(sources)}; missing panel bones={missing}; "
          f"missing facial bones={missing_face}; invalid face objects={bad_sources}")
    for name in face_names[1:]:
        obj = bpy.context.scene.objects.get(name)
        if obj:
            print(f"  {name}: type={obj.type}, armature={obj.find_armature() == arm}, "
                  f"associated={obj in associated}, visible={obj.visible_get()}")
source_controls = sum(1 for arm in arms for bone in arm.data.bones
                      if not bone.hide and arm.pose.bones[bone.name].custom_shape is not None)

with tempfile.TemporaryDirectory() as folder:
    exporter["export"](Path(folder))
    doc = json.loads((Path(folder) / "rig.json").read_text("utf8"))
    roots = [track for track in doc["timelines"] if track.get("rig_index") == -1]
    bone_tracks = [track for track in doc["timelines"] if track.get("rig_index", -2) >= 0]
    exported_controls = [track for track in bone_tracks if track.get("rig_tool", 0) > 0]
    metadata = json.loads(roots[0]["rig_metadata"])
    print(f"exported roots: {[track['name'] for track in roots]}")
    profile = metadata["controls"]
    assert len(exported_controls) >= source_controls, (source_controls, len(exported_controls))
    assert len(profile["chains"]) == 4, f"expected four limb chains, got {len(profile['chains'])}"
    assert all(0 <= chain["ik"] <= 1 for chain in profile["chains"])
    assert all(chain["parent_spaces"] for chain in profile["chains"]), "IK parent spaces were not exported"
    assert all(len(space.get("inverse", [])) == 16 for chain in profile["chains"]
               for space in chain["parent_spaces"]), "Child Of inverse matrices were not exported"
    identity = [1.0 if i % 5 == 0 else 0.0 for i in range(16)]
    assert any(any(abs(a-b) > 1e-5 for a, b in zip(space["inverse"], identity))
               for chain in profile["chains"] for space in chain["parent_spaces"]), \
        "source Child Of inverse offsets unexpectedly all match identity"
    assert all(chain["lock_target"] >= 0 for chain in profile["chains"]), "IK end-lock target was not exported"
    assert all("rig_blend" in next(t for t in bone_tracks if t["rig_index"] == chain["target"])
               for chain in profile["chains"])
    for chain in profile["chains"]:
        target = next(t for t in bone_tracks if t["rig_index"] == chain["target"])
        assert {"RIG_MODE", "RIG_BLEND", "RIG_LOCK", "RIG_PARENT_SPACE", "RIG_STRETCH"}.issubset(
            target["default_values"]), "keyframeable rig property defaults were not exported"
    assert profile["drivers"], "facial driver controls were not exported"
    assert profile["facial_mappings"], "facial transform constraints were not exported"
    assert {"Head", "Eyes", "Eyewhites", "Eyebrows", "Mouth Inside", "Teeth", "Tongue"}.issubset(
        {mesh["name"] for mesh in metadata["meshes"]})
    print("PASS original Ice Cube export")
    print(f"source custom-shape controls: {source_controls}")
    print(f"exported transform controls: {len(exported_controls)}")
    print(f"limb chains: {len(profile['chains'])}; face driver mappings: {len(profile['facial_mappings'])}")
    print(f"IK parent spaces per chain: {[len(chain['parent_spaces']) for chain in profile['chains']]}")
    print(f"end-lock defaults: {[chain['lock'] for chain in profile['chains']]}")
