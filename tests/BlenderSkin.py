"""Compare any rig with Blender, from the exported files to the drawn vertices.

Run with blender -b --factory-startup rig.blend --python-exit-code 1 -P tests/BlenderSkin.py -- [poses] [seed].
Needs c++ and pkg-config for Qt5Gui on PATH. Ice Cube rigs are exported differently and skipped.
"""
import bpy, json, math, random, runpy, shlex, subprocess, sys, tempfile
import numpy as np
from pathlib import Path
from mathutils import Euler, Matrix, Vector
from mathutils.kdtree import KDTree

tests = Path(__file__).resolve().parent
source = tests.parent / "CppProject"


def build(folder):
    """Compile with the matrix methods of the engine, but without the application."""
    cpp = (source/"Render/Matrix.cpp").read_text()

    def section(text, start, end):
        return text[text.index(start):text.index(end, text.index(start))]
    code = "namespace CppProject { using RealType=double; using BoolType=bool; using IntType=int; }\n"
    code += "#define DEGTORAD 0.017453292519943295\n" + (source/"Render/Matrix.hpp").read_text().split('include "Common.hpp"')[1]
    code += "namespace CppProject {\nstruct VecType { double x,y,z; };\nusing MatrixType=Matrix;\n"
    code += "".join(section(cpp, a, b) for a, b in [
        ("Matrix::Matrix(RealType", "Matrix::Matrix(const ArrType"), ("Matrix::Matrix(const Matrix", "Matrix& Matrix::operator=(const ArrType"),
        ("Matrix Matrix::operator*", "VecType Matrix::operator*"), ("void Matrix::SetToIdentity", "VecType Matrix::GetScale"),
        ("Matrix Matrix::Identity", "Matrix Matrix::Perspective"), ("Matrix Matrix::Translation(RealType", "Matrix Matrix::Translation(const VecType"),
        ("Matrix Matrix::Rotation(VecType", "Matrix Matrix::Rotation(const VecType"), ("Matrix Matrix::Scale(RealType", "Matrix Matrix::Scale(const VecType")])
    code += section((source/"Gml/RenderFunc.cpp").read_text(), "MatrixType matrix_build(", "MatrixType matrix_get(") + "}\n"
    (folder/"Matrix.inc").write_text(code)
    flags = lambda kind: shlex.split(subprocess.run(["pkg-config", kind, "Qt5Gui"], capture_output=True, text=True, check=True).stdout)
    subprocess.run(["c++", "-std=c++17", "-O2", "-fPIC", "-fopenmp", "-I", str(folder), "-I", str(source), *flags("--cflags"),
                    str(tests/"BlenderSkin.cpp"), "-o", str(folder/"skin"), *flags("--libs")], check=True)


def basis(values):
    """A pose matrix from editor channels."""
    turn = Euler([-math.radians(v) for v in values[3:6]], "YXZ")
    return Matrix.LocRotScale(Vector(values[:3]) / 16, turn, Vector(values[6:]))


def compare(folder, count, seed):
    api = runpy.run_path(str(source/"BlenderRig.py"))
    arms = [o for o in bpy.context.scene.objects if o.type == "ARMATURE" and o.data.bones]
    arm = arms[0]
    if api["is_ice_cube"](arm):
        print("SKIP Ice Cube rig")
        return 0
    if arm.animation_data:
        arm.animation_data.action = None
    saved = {p.name: p.matrix_basis.copy() for p in arm.pose.bones}
    api["export"](folder)
    tracks = json.loads((folder/"rig.json").read_text("utf8"))["timelines"]
    end = next((i for i, t in enumerate(tracks) if i and t["rig_index"] == -1), len(tracks))
    root, tracks = tracks[0], tracks[:end]
    data = json.loads(root["rig_metadata"])
    bones, properties = list(arm.pose.bones), data["graph"]["properties"]
    names = [b.name for b in arm.data.bones]
    bones = [arm.pose.bones[n] for n in names]
    places = {"POS_X": 0, "POS_Y": 1, "POS_Z": 2, "ROT_X": 3, "ROT_Y": 4, "ROT_Z": 5, "SCA_X": 6, "SCA_Y": 7, "SCA_Z": 8}
    start = []
    for t in tracks:
        row = [0.] * 6 + [1.] * 3
        for key, value in t["keyframes"]["0"].items():
            row[places[key]] = value
        start.append(row)
    for i, p in enumerate(bones):
        error = max(abs(a - b) for x, y in zip(basis(start[i + 1]), saved[p.name]) for a, b in zip(x, y))
        assert error < 1e-4, ("The saved pose changed", p.name, error)
    controls = [i for i, t in enumerate(tracks) if t.get("rig_wire")] or list(range(1, len(bones) + 1))
    random.seed(seed)
    poses = [start]
    reach = float(max(arm.dimensions)) / max(arm.matrix_world.to_scale()) * 16
    for _ in range(count):
        pose = [list(row) for row in start]
        # The rig itself may go anywhere without changing its pose
        pose[0][:6] = [random.uniform(-500, 500) for _ in range(3)] + [random.uniform(-180, 180) for _ in range(3)]
        for i in random.sample(controls, max(1, len(controls) // 5)):
            p = bones[i - 1]
            for axis in range(3):
                pose[i][axis] += 0 if p.lock_location[axis] else random.uniform(-.05, .05) * reach
                pose[i][3 + axis] += 0 if p.lock_rotation[axis] else random.uniform(-35, 35)
                if random.random() < .2 and not p.lock_scale[axis]:
                    pose[i][6 + axis] *= random.uniform(.7, 1.4)
        for i, value in enumerate(properties):
            if random.random() < .4:
                found = random.choice((value["min"], value["max"], random.uniform(value["min"], value["max"])))
                pose[len(bones) + 1 + i][0] = found if value["step"] < 1 else round(found)
        poses.append(pose)
    np.array(poses, np.float64).tofile(folder/"poses")
    done = subprocess.run([str(folder/"skin"), str(folder), str(folder/"poses"), str(folder/"out")], capture_output=True, text=True)
    assert not done.returncode, done.stdout + done.stderr
    print(done.stdout.strip())
    out, at = (folder/"out").read_bytes(), 0

    def take(kind, amount):
        nonlocal at
        found = np.frombuffer(out, kind, amount, at)
        at += amount * found.itemsize
        return found
    parts = [bpy.data.objects[p["name"]] for p in data["parts"]]
    arm.data.pose_position = "POSE"
    worst = []
    for number, pose in enumerate(poses):
        for p, row in zip(bones, pose[1:]):
            p.matrix_basis = basis(row)
        for value, row in zip(properties, pose[len(bones) + 1:]):
            owner = bones[value["bone"]] if value["bone"] >= 0 else arm if value["name"] in {k.strip() for k in arm.keys()} else arm.data
            key = next(k for k in owner.keys() if k.strip() == value["name"])
            owner[key] = type(owner[key])(row[0])
        arm.update_tag()
        arm.data.update_tag()
        bpy.context.view_layer.update()
        groups = [(*(header := take("<i4", 3)), take("<f4", header[1] * 8).reshape(-1, 8), take("<u4", header[2]))
                  for _ in range(take("<i4", 1)[0])]
        mine = np.concatenate([g[3][g[4]][:, :3] for g in groups] + [np.zeros((0, 3))]) / 16
        displays = [(take("<f4", 16).reshape(4, 4).T, take("<i4", 1)[0]) for _ in range(take("<i4", 1)[0])]
        graph = bpy.context.evaluated_depsgraph_get()
        inverse = np.array(arm.matrix_world.inverted())
        theirs = []
        for obj in parts:
            if obj.hide_viewport:
                continue
            final = obj.evaluated_get(graph)
            mesh = final.to_mesh()
            mesh.calc_loop_triangles()
            points = np.empty(len(mesh.vertices) * 3, np.float32)
            mesh.vertices.foreach_get("co", points)
            used = np.empty(len(mesh.loop_triangles) * 3, np.int32)
            mesh.loop_triangles.foreach_get("vertices", used)
            matrix = inverse @ np.array(final.matrix_world)
            theirs.append(points.reshape(-1, 3)[used] @ matrix[:3, :3].T + matrix[:3, 3])
            final.to_mesh_clear()
        theirs = np.concatenate(theirs + [np.zeros((0, 3))])
        assert len(mine) == len(theirs) or "--loose" in sys.argv, ("Different triangles", number, len(mine) // 3, len(theirs) // 3)
        apart = 0
        for a, b in ((mine, theirs), (theirs, mine)):
            a, b = (np.unique(np.round(x, 6), axis=0) for x in (a, b))
            tree = KDTree(len(b))
            for i, point in enumerate(b):
                tree.insert(point, i)
            tree.balance()
            # Large meshes are only sampled
            apart = max([apart] + [tree.find(point)[2] for point in a[::len(a) // 20000 + 1]])
        # Controls are drawn where Blender has the bone
        base = (api["convert"](Matrix(json_matrix(root["rig_rest"]))) @ api["convert"](basis(pose[0]))).inverted()
        handle = 0
        for p, (shown, _) in zip(bones, displays):
            owner = p.custom_shape_transform or p
            wanted = owner.matrix @ owner.bone.matrix_local.inverted() @ p.bone.matrix_local
            wanted = api["convert"](wanted)
            place = base @ Matrix(shown.tolist())
            handle = max(handle, max(abs(a - b) for x, y in zip(place, wanted) for a, b in zip(x[:3], y[:3])))
        worst.append((apart, handle / 16, number))
    apart, handles = [w[0] for w in worst], [w[1] for w in worst]
    print(f"vertices: saved pose {apart[0]:.6f}, median {np.median(apart):.6f}, worst {max(apart):.6f} (pose {int(np.argmax(apart))})")
    print(f"controls: saved pose {handles[0]:.6f}, median {np.median(handles):.6f}, worst {max(handles):.6f} (pose {int(np.argmax(handles))})")
    return np.median(apart)


def json_matrix(text):
    values = json.loads(text)
    return [[values[4 * column + row] / (16 if column == 3 and row < 3 else 1) for column in range(4)] for row in range(4)]


if __name__ == "__main__":
    extra = [v for v in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []) if v.isdigit()]
    with tempfile.TemporaryDirectory() as folder:
        build(Path(folder))
        assert compare(Path(folder), int(extra[0]) if extra else 20, int(extra[1]) if len(extra) > 1 else 1) < 1e-3
    print("PASS rig evaluation and skinning")
