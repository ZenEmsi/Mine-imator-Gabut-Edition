"""Run with blender -b --factory-startup --python-exit-code 1 -P tests/BlenderRig.py."""
import bpy
import json
import sys
import runpy
import struct
import tempfile
from pathlib import Path
from mathutils import Matrix, Vector

processor = runpy.run_path(str(Path(__file__).resolve().parents[1] / "CppProject/BlenderRig.py"))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def create(count):
    bpy.ops.object.armature_add(enter_editmode=True)
    obj = bpy.context.object
    obj.name = f"Creature {count}"
    obj.location = (2, -4, count)
    obj.rotation_euler = (.32, -.56, .71)
    obj.scale = (2, .75, 1.3)
    bones = obj.data.edit_bones
    for i in range(count):
        b = bones[0] if not i else bones.new("tentacle")
        b.name = f"触手 {i}"
        if i:
            b.parent = bones[i-1 if i < 30 else 1]
            b.head = b.parent.tail
            b.use_connect = True
        b.tail = b.head + Vector((.2, .5, .1 + i*.01))
        b.roll = .03*i
    bpy.ops.object.mode_set(mode="OBJECT")
    for j in range(2):
        mesh = bpy.data.meshes.new("fin")
        mesh.from_pydata([(0,0,0),(1,0,0),(0,1,0)],[],[(0,1,2)])
        ob = bpy.data.objects.new("fin", mesh)
        scene.collection.objects.link(ob)
        ob.location = (j, 2, 1)
        ob.scale = (.7, .9, .8)
        ob.modifiers.new("skin", "ARMATURE").object = obj
        for i, b in enumerate(obj.data.bones):
            group = ob.vertex_groups.new(name=b.name)
            group.add([0], (i+1)/count, "REPLACE")
            if i == 1:
                group.add([1], 1, "REPLACE")
    obj.pose.bones[0].rotation_quaternion = (.6,.8,0,0)


def matrix(seq):
    return Matrix([seq[j:j+4] for j in range(0,16,4)]).transposed()


def check(folder):
    doc = json.loads((folder/"rig.json").read_text("utf8"))
    tracks = doc["timelines"]
    assert len(tracks) == 36
    for number, root in enumerate(t for t in tracks if t["rig_index"] == -1):
        obj = scene.objects[root["name"]]
        metadata = json.loads(root["rig_metadata"])
        bones = list(obj.data.bones)
        assert len(bones) == len(metadata["bones"])
        assert len(metadata["meshes"]) == 2
        local = [matrix(json.loads(t["rig_rest"])) for t in tracks[tracks.index(root)+1:][:len(bones)]]
        ids = {root["id"]: Matrix.Identity(4)}
        with (folder/f"{number}.bin").open("rb") as f:
            assert struct.unpack("<4sI", f.read(8)) == (b"MIR1",len(bones))
            binds = [matrix(struct.unpack("<16f",f.read(64))) for b in bones]
            corners = []
            for _ in range(6):
                *a,n = struct.unpack("<8fI",f.read(36))
                weights = [struct.unpack("<If",f.read(8)) for j in range(n)]
                assert not n or abs(sum(w for i,w in weights)-1)<1e-5
                corners.append((Vector(a[:3]),weights))
            assert not f.read()
        obj.data.pose_position = "POSE"
        for b in obj.pose.bones:
            b.rotation_mode = "XYZ"
            b.rotation_euler = (0,0,0)
        for selected in range(-1,len(bones)):
            if selected >= 0:
                obj.pose.bones[selected].rotation_euler.x = .4
            bpy.context.view_layer.update()
            deps = bpy.context.evaluated_depsgraph_get()
            skin = []
            for i,b in enumerate(bones):
                t = tracks[tracks.index(root)+1+i]
                assert t["name"] == b.name
                expected = tracks[tracks.index(root)+1+list(obj.data.bones.keys()).index(b.parent.name)] if b.parent else root
                assert t["parent"] == expected["id"]
                ids[t["id"]] = ids[t["parent"]] @ local[i] @ Matrix.Rotation(.4 if selected==i else 0,4,"X")
                skin.append(ids[t["id"]] @ binds[i])
            world = matrix(json.loads(root["rig_rest"]))
            for j, mesh in enumerate(metadata["meshes"]):
                evaluated = scene.objects[mesh["name"]].evaluated_get(deps)
                for k,v in enumerate(evaluated.data.vertices):
                    pos,weights = corners[3*j+k]
                    p = sum(((skin[i] @ pos)*w for i,w in weights),Vector()) if weights else pos
                    delta = (world @ p / 16 - evaluated.matrix_world @ v.co).length
                    assert delta < .0002, (selected,j,k,delta)
            if selected>=0:
                obj.pose.bones[selected].rotation_euler.x = 0


def check_controller_export():
    bpy.ops.object.armature_add(enter_editmode=True)
    arm = bpy.context.object
    arm.name = "Ice Cube control fixture"
    edit = arm.data.edit_bones
    edit[0].name = "Root"
    base = edit.new("Left Shoulder")
    base.head, base.tail = (0, 0, 0), (0, 1, 0)
    upper = edit.new("Left Arm Upper FK")
    upper.head, upper.tail, upper.parent = (0, 1, 0), (0, 2, 0), base
    lower = edit.new("Left Arm Lower FK")
    lower.head, lower.tail, lower.parent = (0, 2, 0), (0, 3, 0), upper
    for name, head, tail in (
        ("Left Arm Upper Deform", (0,1,0), (0,2,0)),
        ("Left Arm Lower Deform", (0,2,0), (0,3,0)),
        ("Left Arm IK", (1,1,0), (1,2,0)),
        ("Left Arm IK Pole", (1,2,0), (1,3,0)),
        ("Left Arm Wrist Control", (0,3,0), (0,4,0)),
        ("Left Arm Twist", (0,3,0), (0,3.5,0)),
        ("Left Arm Spline", (0,1,0), (0,2,0)),
        ("Left Arm Tweak 1", (0,1.5,0), (.5,1.5,0)),
    ):
        bone = edit.new(name)
        bone.head, bone.tail = head, tail
        if name == "Left Arm Spline":
            bone.use_deform = True
    bpy.ops.object.mode_set(mode="OBJECT")
    arm["left_arm_ik"] = .37
    shape_mesh = bpy.data.meshes.new("control shape")
    shape_mesh.from_pydata([(0,0,0),(1,0,0)], [(0,1)], [])
    shape = bpy.data.objects.new("control shape", shape_mesh)
    scene.collection.objects.link(shape)
    arm.pose.bones["Left Arm Tweak 1"].custom_shape = shape
    bones = list(arm.data.bones)
    tracks = [dict(id=f"fixture{i}") for i in range(len(bones))]
    used = {list(arm.data.bones.keys()).index("Left Arm Spline")}
    profile = processor["control_profile"](arm, bones, tracks, used, False)
    assert len(profile["chains"]) == 1
    assert abs(profile["chains"][0]["ik"] - .37) < 1e-6, "continuous source IK/FK blend was reduced to a toggle"
    target_index = profile["chains"][0]["target"]
    assert abs(tracks[target_index]["rig_blend"] - .37) < 1e-6, "source blend default was not preserved"
    idx = list(arm.data.bones.keys()).index("Left Arm Tweak 1")
    assert tracks[idx].get("rig_wire"), "custom-shaped source control wire was not exported"
    assert tracks[idx].get("rig_tool", 0) >= 3, "secondary source control should be available in Controls: All"
    assert tracks[idx].get("rig_control") is False, "source control must remain visible and selectable"
    bpy.data.objects.remove(shape, do_unlink=True)
    bpy.data.objects.remove(arm, do_unlink=True)


with tempfile.TemporaryDirectory() as folder:
    check_controller_export()
    create(2)
    create(32)
    path = sys.argv[sys.argv.index("--")+1] if "--" in sys.argv else str(Path(folder)/"fixture.blend")
    bpy.ops.wm.save_as_mainfile(filepath=path)
    bpy.ops.wm.open_mainfile(filepath=path,load_ui=False,use_scripts=False)
    scene = bpy.context.scene
    processor["export"](Path(folder))
    check(Path(folder))
    processor["export"](Path(folder), False, False, False, False, False)
    flat = json.loads((Path(folder)/"rig.json").read_text("utf8"))
    roots = [t for t in flat["timelines"] if t["rig_index"] == -1]
    assert all(matrix(json.loads(r["rig_rest"])) == Matrix.Identity(4) for r in roots)
    assert all(not json.loads(r["rig_metadata"])["meshes"] for r in roots)
    assert all(t["parent"] in [r["id"] for r in roots] for t in flat["timelines"] if t["rig_index"] >= 0)
    print("PASS options, rest, hierarchy, all 34 single-bone rotations and source controller export")
