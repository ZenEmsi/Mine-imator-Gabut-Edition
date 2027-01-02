"""Run with blender -b --factory-startup --disable-autoexec ice_cube.blend --python-exit-code 1 -P tests/IceCubePanel.py.

Requires the unmodified Ice Cube 2.1.1 asset and a Blender build with Cycles.
"""
import json
import re
import runpy
import tempfile
from pathlib import Path

import bpy

processor = runpy.run_path(str(Path(__file__).resolve().parents[1] / "CppProject/BlenderRig.py"))
scene = bpy.context.scene
previous = scene.render.engine, scene.cycles.samples
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder)
    # Mirror the shared native schema, including per-side emotion switches.
    source = (Path(__file__).resolve().parents[1] / "CppProject/BlenderRig.cpp").read_text("utf8")
    schema = source.split("static const QVector<IceOption>& iceOptions()")[1].split("return items;")[0]
    keys = []
    for line in schema.splitlines():
        match = re.search(r'(?:amount|choice)\(.*?,"([^"]+)"', line)
        if match:
            keys.extend([match[1] + side for side in "LR"] if "+side" in line else [match[1]])
    assert len(set(keys)) == len(keys) == 55
    processor["export"](path, panel=dict(arm_type=1, left_fingers=1, right_fingers=0,
                                         eyelashes=2, round_jaw=1, tongue=1))
    assert (scene.render.engine, scene.cycles.samples) == previous
    doc = json.loads((path / "rig.json").read_text("utf8"))
    root = next(t for t in doc["timelines"] if t["rig_index"] == -1)
    rig = json.loads(root["rig_metadata"])
    channels = processor["Channels"](rig["controls"]["properties"])
    settings = {p["key"]: p["initial"] for p in channels if "key" in p}
    # Everything in the import dialog stays adjustable. Lashes are chosen with a
    # handle and the lines of each side share a property
    lines = {key for key in keys if key.startswith("emotion_") and key[-2:] in ("_L", "_R")}
    assert set(keys) - lines - {"eyelashes"} | {"emotion_lines_L", "emotion_lines_R"} == set(settings)
    assert settings["arm_type"] == 1 and settings["left_fingers"] == 1 and settings["right_fingers"] == 0
    assert settings["round_jaw"] == 1 and settings["tongue"] == 1
    print("PASS Ice Cube panel settings are properties that start with the chosen values")
    parts = rig["controls"]["parts"]
    shown = {}
    start = 0
    for mesh in rig["meshes"]:
        end = start + mesh["triangles"] * 3
        rules = [[tuple(rule) for rule in part[2]] for part in parts if start <= part[0] < end]
        assert all(part[1] <= end for part in parts if start <= part[0] < end)
        shown[mesh["name"]] = rules
        start = end
    when = lambda key, *values: tuple(channels.condition(key, values))
    for side in ("Left", "Right"):
        for kind, name in enumerate(("4x4", "4x3", "3x3")):
            for fingers in (0, 1):
                mesh = f"{side} Arm {name}" + " Fingers" * fingers
                assert set(shown[mesh][0]) == {when("arm_type", kind), when(side.lower() + "_fingers", fingers)}
    assert shown["Tongue"] == [[when("tongue", 1)]] and shown["Happy Eyes"] == [[when("emotion_eye_shape", 3)]]
    assert shown["Blush"] == [[when("blush_strength", 1)]] and when("blush_strength", 1)[1:] == (2, 0)
    # Masks take the mouth and the eye sockets out of the head
    assert sorted(shown["Head"]) == sorted([[when("emotion_eye_shape", 0)], [when("cartoon_mouth", 0)]])
    assert {rule for rules in shown["Emotion Lines Left"] for rule in rules} == {
        when("emotion_eye_shape", 0), *((channels.find("emotion_lines_L"), 1, bit) for bit in range(7))}
    print("PASS conditions of everything the settings switch between")
    meshes = {m["name"]: m for m in rig["meshes"] if m["triangles"]}
    assert {"Left Arm 4x3 Fingers", "Right Arm 4x3", "Tongue", "Eyelashes Andromeda"} <= meshes.keys()
    # Extrusion needs a separate material group for each editable guide.
    guides = [meshes[name] for name in ("Head Extrude", "Hat Layer Extrude")]
    groups = [mesh["materials"][0]["group"] for mesh in guides]
    assert len(set(groups)) == 2 and all(mesh["triangles"] == 6 * 8 * 8 * 2 for mesh in guides)
    print("PASS Ice Cube extrusion guides", groups)
    tongue_group = meshes["Tongue"]["materials"][0]["group"]
    tongue_id = root["rig_material_textures"][tongue_group]
    assert tongue_id != root["rig_material_textures"][meshes["Head"]["materials"][0]["group"]]
    assert any(item["id"] == tongue_id and (path / item["filename"]).is_file() for item in doc["resources"])
    tongue_grid = next(g for g in rig["controls"]["expressions"]
                       if rig["bones"][g["control"]]["name"] == "Tongue Bendy Tail")
    assert tongue_grid["corners"] and any(any(row) for row in tongue_grid["shapes"])
    assert all(v == 0 for row in tongue_grid["shapes"] for i, v in enumerate(row) if i % 5 >= 3)
    group = meshes["Eyes"]["materials"][0]["group"]
    eye_id = root["rig_material_textures"][group]
    filename = next(r["filename"] for r in doc["resources"] if r["id"] == eye_id)
    assert all(issue["filename"] != filename for issue in doc["texture_issues"])
    image = bpy.data.images.load(str(path / filename))
    assert tuple(image.size) == (64 * 7, 64)  # Seven eye styles side by side
    pixels = image.pixels[:]
    tiles = {tuple(pixels[row*448*4 + tile*64*4 + component]
                   for row in range(64) for component in range(64*4)) for tile in range(7)}
    assert len(tiles) == 7
    styles = rig["controls"]["styles"]
    assert styles["eyes"]["groups"] == [group] and styles["eyes"]["count"] == 7
    assert styles["lashes"]["default"] == 2
    assert {i for a,b,i in styles["lashes"]["ranges"] if b > a} == {1,2,3}
    # A solid fallback has neither the dark pupil nor the bright highlight
    visible = [pixels[i] for i in range(0, len(pixels), 4) if pixels[i+3] > .9]
    assert min(visible) < .05 and max(visible) > .9
    bpy.data.images.remove(image)
    assert abs(json.loads(root["rig_rest"])[0] - .6) < .0001
    assert rig["controls"]["constraints"]
    tracks = {t["name"]: t for t in doc["timelines"]}
    assert tracks["Left Fingers Main"]["rig_wire"] and tracks["Left Finger Index"]["rig_wire"]
    # Bones without any effect stay behind in Blender, and indices follow
    outer = len(rig["bones"]) - rig["controls"]["inner"]
    bones = [t for t in doc["timelines"] if t["rig_index"] >= 0 and t.get("rig_mode_role") != 4]
    assert [t["name"] for t in bones] == [b["name"] for b in rig["bones"][:outer]]
    assert all("rig_wire" in t for t in bones) and outer < 112
    parents = rig["controls"]["parents"]
    assert all(parents[i] < i for i in range(outer, len(parents)))
    hidden = {rig["bones"][item["bone"]]["name"]: [tuple(rule) for rule in item["when"]] for item in rig["controls"]["handles_when"]}
    assert hidden["Right Fingers Main"] == [when("right_fingers", 1)] and hidden["Tongue Bendy Tail"] == [when("tongue", 1)]
    assert len(rig["controls"]["parents"]) == len(rig["bones"])
    # Every body part uses one copy of the skin
    skins = {root["rig_material_textures"][m["group"]] for mesh in rig["meshes"]
             for m in mesh["materials"] if m["name"] == "Skin"}
    assert len(skins) == 1
    assert {a["id"] for a in doc["resources"] if a["type"] == "skin" and a["player_skin"]} == skins
    assert all(a["type"] == "texture" for a in doc["resources"] if a["id"] not in skins)
    projection = rig["controls"]["projection"]
    assert len(projection["planes"]) == 3 and set(projection["ids"]) == {0, 1, 2}
    assert len(projection["corners"]) == len(projection["ids"])
    assert {m["input_type"] for m in rig["controls"]["facial_mappings"]} == {0, 1, 2}
    for chain in rig["controls"]["chains"]:
        assert abs(chain["bend"] - 125 * 3.14159265 / 180) < .0001
        name = rig["bones"][chain["upper"]]["name"]
        is_arm = "Arm" in name
        assert bool(chain["hand"]) == is_arm
        assert chain["lock"] != is_arm
    mouth = rig["controls"]["morph"]
    assert len(mouth["x"]) == len(mouth["y"]) == 7
    assert len(mouth["shapes"]) == 49 and not any(mouth["shapes"][24])
    assert any(mouth["shapes"][3])
    # What settings do to a grid is recorded in grids of their own
    gains = {(rig["bones"][g["control"]]["name"], *sorted(channels[g[0]]["key"] for g in g["gain"])) for g in rig["controls"]["expressions"]}
    assert {("Mouth Control", "cartoon_mouth", "jaw_strength"), ("Mouth Control", "cartoon_mouth", "jaw_shape", "jaw_strength", "round_jaw"),
            ("Eyebrows", "fluid_face_strength"), ("Left Eye Blink", "blink_position", "emotion_eye_shape"),
            ("Right Eye Blink", "emotion_eye_shape")} <= gains
    controls = {}
    for g in rig["controls"]["expressions"]:
        controls.setdefault(rig["bones"][g["control"]]["name"], g)
    for name in ("Mouth Left", "Mouth Right", "Mouth Upper", "Mouth Lower"):
        grid = controls[name]
        assert grid["uv_only"] and any(any(row) for row in grid["shapes"])
        # Only the small correction left after skinning, never the whole motion
        assert all(abs(v) < 2 for row in grid["shapes"] for i, v in enumerate(row) if i % 5 < 3)
    assert {"Eyelid Upper Control", "Eyelid Lower Control", "F_Emote"} <= controls.keys()
    for name in ("Eyelid Upper Control", "Eyelid Lower Control"):
        grid = controls[name]
        # Open eyes first, then the same positions with both eyes shut
        assert len(grid["blinks"]) == 2 and set(grid["sides"]) == {0, 1}
        assert len(grid["shapes"]) == 2 * len(grid["x"]) * len(grid["y"])
    assert any("blink" in m for m in rig["controls"]["facial_mappings"])
    start = 0
    for mesh in rig["meshes"]:
        end = start + mesh["triangles"] * 3
        if mesh["name"].startswith("Eyelashes"):
            blinks = [grid for grid in rig["controls"]["expressions"]
                      if rig["bones"][grid["control"]]["name"].endswith("Eye Blink")]
            assert sum(any(start <= i < end for i in grid["corners"]) for grid in blinks) == 4
        start = end
    arm = bpy.data.objects["Ice Cube"]
    body = [bpy.data.objects[n] for n in ("Body", "Body Outer")]
    controls = rig["controls"]
    tracks = [t for t in doc["timelines"] if t.get("rig_mode_role") == 4]
    assert [t["name"] for t in tracks] == [p["name"] for p in controls["properties"]]
    assert [t["rig_index"] for t in tracks] == list(range(outer, outer + len(tracks)))
    assert all(t["keyframes"]["0"].get("TRANSITION") == ("instant" if p["step"] == 1 or "target" in p or t.get("rig_mode_target") else None)
               for t, p in zip(tracks, controls["properties"]))
    for chain in controls["chains"]:
        track = tracks[chain["influence"]]
        target = next(t for t in doc["timelines"] if t["id"] == track["rig_mode_target"])
        assert target["name"] == rig["bones"][chain["target"]]["name"]
        assert track["keyframes"]["0"]["TRANSITION"] == "instant"
        assert chain["fold"]["places"] != chain["fold_smooth"]["places"]
        fold = chain["fold"]
        assert len(fold["angles"]) == len(fold["places"]) == len(fold["fixes"]) and max(fold["fixes"]) > .5
        # Wide arms stay where they are, the others move by half a pixel
        name = rig["bones"][chain["upper"]]["name"]
        assert all(abs(sum(abs(v) for v in shift) - (.8 if "Arm" in name and kind else 0)) < .001
                   for kind, shift in enumerate(chain["shifts"]))
    live = {*processor["BODY_SHAPES"], *processor["FACE_SHAPES"], *processor["SWITCHED_SHAPES"],
            "head_squish", "body_squish", "emotion_eye_shape"}
    assert {s["key"] for s in controls["shapes"] if s["corners"]} == live
    for key, (label, low, high) in processor["FACE_SHAPES"].items():
        segments = [s for s in controls["shapes"] if s["key"] == key]
        indices = {s["property"] for s in segments}
        assert len(indices) == 1 and key in settings
        i = indices.pop()
        assert tracks[i]["name"] == label and controls["properties"][i]["initial"] == settings[key]
        assert segments[0]["start"] >= low and segments[-1]["end"] <= high
        assert all(s["start"] < s["end"] and s["offsets"] and s["corners"] for s in segments)
        if key in ("mouth_depth", "eyebrow_taper", "teeth_curve"):
            assert len(segments) > 1
    print("PASS animated settings", sorted(live))
    anchors = controls["anchors"]
    assert len(anchors["rests"]) == len(anchors["places"]) == len(anchors["limbs"])
    assert len(anchors["corners"]) == len(anchors["slots"]) and {0, 1, 2, 3} <= set(anchors["limbs"])
    for key in processor["BODY_SHAPES"]:
        arm["breast_size"] = .6 if key == "breast_angle" else 0.
        before, changes = processor["body_shapes"](arm, body)
        arm[key] = .8
        after, _ = processor["body_shapes"](arm, body)
        for o in body:
            base = before.get(o.name, 0)
            assert abs(after[o.name] - base).max() > .01, key
            assert abs(after[o.name] - base - changes[key][o.name] * .8).max() < .15, key
        arm[key] = 0.
        arm["breast_size"] = 0.
    print("PASS Ice Cube body shapes, eye styles, blinking lashes and IK locks")
