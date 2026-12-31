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
        b.name = "Head" if count == 2 and i == 0 else f"触手 {i}"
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
        if count == 2 and j == 0:
            ob.name = "Head"
        scene.collection.objects.link(ob)
        material = bpy.data.materials.new(f"fin material {j}")
        material.diffuse_color = (0.2 + 0.6*j, 0.4, 0.8 - 0.6*j, 1)
        ob.data.materials.append(material)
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
    assert all(root["alpha_mode"] == 0 for root in tracks if root["rig_index"] == -1)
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
            assert struct.unpack("<4sI", f.read(8)) == (b"MIR2",len(bones))
            binds = [matrix(struct.unpack("<16f",f.read(64))) for b in bones]
            corners = []
            for _ in range(6):
                *a,material,n = struct.unpack("<8fII",f.read(40))
                weights = [struct.unpack("<If",f.read(8)) for j in range(n)]
                assert not n or abs(sum(w for i,w in weights)-1)<1e-5
                corners.append((Vector(a[:3]),weights,material))
            if number == 0:
                assert corners[2][1] == [(0, 1.0)]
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
                    pos,weights,material = corners[3*j+k]
                    p = sum(((skin[i] @ pos)*w for i,w in weights),Vector()) if weights else pos
                    delta = (world @ p / 16 - evaluated.matrix_world @ v.co).length
                    if mesh["name"] == "Head" and k == 2 and selected == 0:
                        continue  # Deliberate Head fallback for an unweighted source vertex.
                    assert delta < .0002, (selected,j,k,delta)
            if selected>=0:
                obj.pose.bones[selected].rotation_euler.x = 0
        assert len(root["rig_material_textures"]) == 3
        assert {corner[2] for corner in corners} == {1, 2}
        assert len({r["id"] for r in doc["resources"]}) == len(doc["resources"])
        assert len({r["filename"] for r in doc["resources"]}) == len(doc["resources"])
        assert all((folder / resource["filename"]).is_file() for resource in doc["resources"])


def check_face_source_aliases():
    global scene
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene


def check_ik_wires_in_fk_mode():
    global scene
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    bpy.ops.object.armature_add(enter_editmode=True)
    arm = bpy.context.object
    arm.name = "Test Rig"
    arm["left_arm_ik"] = 0.0
    edit = arm.data.edit_bones
    edit[0].name = "Root"
    names = ["Left Arm Upper FK", "Left Arm Lower FK", "Left Arm IK",
             "Left Arm IK Pole", "Left Arm Wrist Control", "Left Arm Twist",
             "Left Arm Upper Deform", "Left Arm Lower Deform", "Left Arm Spline"]
    bones = {name: edit.new(name) for name in names}
    bones["Left Arm Upper FK"].parent = edit["Root"]
    bones["Left Arm Lower FK"].parent = bones["Left Arm Upper FK"]
    bones["Left Arm Wrist Control"].parent = bones["Left Arm Lower FK"]
    bones["Left Arm Twist"].parent = bones["Left Arm Wrist Control"]
    bones["Left Arm Upper Deform"].parent = edit["Root"]
    bones["Left Arm Lower Deform"].parent = bones["Left Arm Upper Deform"]
    bones["Left Arm Spline"].parent = bones["Left Arm Upper Deform"]
    for i, bone in enumerate(bones.values(), 1):
        bone.head = (i * .1, 0, 0)
        bone.tail = (i * .1, .2, 0)
    bpy.ops.object.mode_set(mode="OBJECT")
    shape_mesh = bpy.data.meshes.new("Control shape")
    shape_mesh.from_pydata([(0,0,0), (1,0,0)], [(0,1)], [])
    shape = bpy.data.objects.new("Control shape", shape_mesh)
    scene.collection.objects.link(shape)
    for name in ("Left Arm IK", "Left Arm IK Pole"):
        arm.pose.bones[name].custom_shape = shape
    ordered = list(arm.data.bones)
    tracks = [{"id": str(i)} for i in range(len(ordered))]
    used = {next(i for i,b in enumerate(ordered) if b.name == "Left Arm Spline")}
    chains = processor["control_profile"](arm, ordered, tracks, used)
    assert len(chains["chains"]) == 1 and chains["chains"][0]["ik"] is False
    target = next(i for i,b in enumerate(ordered) if b.name == "Left Arm IK")
    pole = next(i for i,b in enumerate(ordered) if b.name == "Left Arm IK Pole")
    assert tracks[target]["rig_stretch"] is False
    assert tracks[target]["rig_wire"]
    assert tracks[pole]["rig_wire"]
    assert tracks[target]["rig_mode_gizmo_hidden"] is True
    assert tracks[pole]["rig_mode_hidden"] is True
    arm["left_arm_stretch"] = 1.0
    processor["control_profile"](arm, ordered, tracks, used)
    assert tracks[target]["rig_stretch"] is True
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    bpy.ops.object.armature_add()
    arm = bpy.context.object
    arm["face_rig"] = True
    arm["tongue"] = True
    bpy.ops.object.mode_set(mode="EDIT")
    arm.data.edit_bones[0].name = "Mouth"
    arm.data.edit_bones["Mouth"].tail = (0, 0, 0.1)
    head = arm.data.edit_bones.new("Head")
    head.head = (0, 0, 2)
    head.tail = (0, 0, 3)
    for i, name in enumerate(("Mouth Left", "Mouth Right", "Mouth Upper", "Mouth Lower",
                              "Left Eye", "Right Eye", "Left Eyebrow", "Right Eyebrow"), 1):
        bone = arm.data.edit_bones.new(name)
        bone.head = (0, i, 0)
        bone.tail = (0, i, 0.1)
    bpy.ops.object.mode_set(mode="OBJECT")

    def mesh(name):
        data = bpy.data.meshes.new(name)
        data.from_pydata([(0, 0, 0), (1, 0, 0), (0, 1, 0)], [], [(0, 1, 2)])
        obj = bpy.data.objects.new(name, data)
        scene.collection.objects.link(obj)
        obj.modifiers.new("Armature", "ARMATURE").object = arm
        return obj

    objects = {name: mesh(name) for name in (
        "Head Faceless", "Head", "Eyewhites", "Eyes", "Eyebrows",
        "Mouth Inside", "Mouth opening", "Upper teeth", "Lower teeth", "Tongue")}
    objects["Head Faceless"].location.z = 2.8
    # Mirror the source rig: parent-inverse cancels the face object's world
    # matrix, but matrix_basis still contains its placement on the head.
    eye = objects["Eyes"]
    eye.parent = arm
    eye.location = (0, -.4, 2.75)
    eye.matrix_parent_inverse = eye.matrix_basis.inverted()
    head_index = next(i for i,b in enumerate(arm.data.bones) if b.name == "Head")
    assert processor["face_rigid_bone"](objects["Eyes"], arm, {"Head": head_index}, Matrix.Identity(4)) == head_index
    for name, obj in objects.items():
        if name != "Head Faceless":
            obj.hide_render = True
    sources = processor["face_sources"](arm)
    assert {obj.name for obj in sources} == {
        "Eyewhites", "Eyes", "Eyebrows", "Mouth opening",
        "Upper teeth", "Lower teeth", "Tongue"}
    assert "Mouth Inside" not in {obj.name for obj in sources}
    assert "Head" not in {obj.name for obj in sources}
    objects["Head"].hide_render = False
    assert "Head" not in {obj.name for obj in processor["face_sources"](arm)}
    objects["Head"].hide_render = True
    mouth_group = objects["Head"].vertex_groups.new(name="Mouth Upper")
    mouth_group.add([0, 1, 2], 1.0, "REPLACE")
    # The hidden source mouth mesh has a parent-inverse-canceled placement.
    # Export must use matrix_world for it, not the stale matrix_basis offset.
    internal_head = objects["Head"]
    internal_head.parent = arm
    internal_head.location = (0, 0, 2.8)
    internal_head.matrix_parent_inverse = internal_head.matrix_basis.inverted()
    assert "Head" in {obj.name for obj in processor["face_sources"](arm)}
    with tempfile.TemporaryDirectory() as folder:
        processor["export"](Path(folder))
        doc = json.loads((Path(folder)/"rig.json").read_text("utf8"))
        root = next(t for t in doc["timelines"] if t["rig_index"] == -1)
        meshes = json.loads(root["rig_metadata"])["meshes"]
        by_name = {mesh["name"]: mesh for mesh in meshes}
        assert "Head" in by_name and by_name["Head"]["triangles"] == 1
        assert abs(matrix(by_name["Head"]["transform"])[2][3]) < 1e-5
        assert "Head Faceless" in by_name and "Eyes" in by_name
        assert abs(matrix(by_name["Head Faceless"]["transform"])[2][3] - 44.8) < 1e-5
        eye_transform = matrix(by_name["Eyes"]["transform"])
        assert abs(eye_transform[1][3] + 6.4) < 1e-5
        assert abs(eye_transform[2][3] - 44.0) < 1e-5
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene


with tempfile.TemporaryDirectory() as folder:
    check_face_source_aliases()
    check_ik_wires_in_fk_mode()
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
    print("PASS options, rest, hierarchy and all 34 single-bone rotations")

