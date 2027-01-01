"""Run with blender -b --factory-startup --disable-autoexec ice_cube.blend --python-exit-code 1 -P tests/IceCubePanel.py.

Requires the unmodified Ice Cube 2.1.1 asset and a Blender build with Cycles.
"""
import json
import runpy
import tempfile
from pathlib import Path

import bpy

processor = runpy.run_path(str(Path(__file__).resolve().parents[1] / "CppProject/BlenderRig.py"))
scene = bpy.context.scene
previous = scene.render.engine, scene.cycles.samples
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder)
    processor["export"](path, panel=dict(arm_type=1, left_fingers=1, right_fingers=0,
                                         eyelashes=2, round_jaw=1, tongue=1))
    assert (scene.render.engine, scene.cycles.samples) == previous
    doc = json.loads((path / "rig.json").read_text("utf8"))
    root = next(t for t in doc["timelines"] if t["rig_index"] == -1)
    rig = json.loads(root["rig_metadata"])
    meshes = {m["name"]: m for m in rig["meshes"] if m["triangles"]}
    assert {"Left Arm 4x3 Fingers", "Right Arm 4x3", "Tongue", "Eyelashes Andromeda"} <= meshes.keys()
    group = meshes["Eyes"]["materials"][0]["group"]
    eye_id = root["rig_material_textures"][group]
    filename = next(r["filename"] for r in doc["resources"] if r["id"] == eye_id)
    assert all(issue["filename"] != filename for issue in doc["texture_issues"])
    image = bpy.data.images.load(str(path / filename))
    assert tuple(image.size) == (64, 64)
    pixels = image.pixels[:]
    # A solid fallback has neither the dark pupil nor the bright highlight
    visible = [pixels[i] for i in range(0, len(pixels), 4) if pixels[i+3] > .9]
    assert min(visible) < .05 and max(visible) > .9
    bpy.data.images.remove(image)
    start = 0
    for mesh in rig["meshes"]:
        end = start + mesh["triangles"] * 3
        if mesh["name"] == "Eyelashes Andromeda":
            blinks = [grid for grid in rig["controls"]["expressions"]
                      if rig["bones"][grid["control"]]["name"].endswith("Eye Blink")]
            assert len(blinks) == 2
            assert all(any(start <= i < end for i in grid["corners"]) for grid in blinks)
        start = end
    print("PASS Ice Cube panel, procedural eye texture and blinking eyelashes")
