"""Compare BlenderIceCubeReference.py output with a Mine-imator capture.

The Mine-imator capture must use the same JSON shape and case names as the
Blender reference. Matrices are row-major flattened 4x4 values in editor units.
"""
import argparse
import json
import math
import sys
from pathlib import Path


def read(path):
    return json.loads(Path(path).read_text(encoding="utf8"))


def matrix_metrics(a, b):
    if len(a) != 16 or len(b) != 16:
        raise ValueError("bone matrix must contain 16 row-major values")
    position = math.sqrt(sum((a[i] - b[i]) ** 2 for i in (3, 7, 11)))
    # Rotation comparison is invariant to small scale drift: normalize the
    # three basis columns before taking the trace of R_a^T * R_b.
    def basis(m):
        cols = [[m[row * 4 + col] for row in range(3)] for col in range(3)]
        return [[v / max(math.sqrt(sum(x * x for x in col)), 1e-30)
                 for v in col] for col in cols]
    ra, rb = basis(a), basis(b)
    trace = sum(sum(ra[k][row] * rb[k][row] for k in range(3))
                for row in range(3))
    angle = math.degrees(math.acos(max(-1.0, min(1.0, (trace - 1.0) * 0.5))))
    # Maximum basis-axis deviation catches orientation errors independently of
    # translation and makes the report easier to diagnose than a matrix norm.
    axis = max(
        math.degrees(math.acos(max(-1.0, min(1.0,
            sum(ra[k][i] * rb[k][i] for i in range(3))))))
        for k in range(3)
    )
    return position, angle, axis


def compare(reference, target, position_tolerance=0.05,
            rotation_tolerance=0.1, vertex_tolerance=0.05):
    failures = []
    totals = {"bones": 0, "vertices": 0, "visibility": 0}
    target_cases = {case["name"]: case for case in target["cases"]}
    for src in reference["cases"]:
        name = src["name"]
        dst = target_cases.get(name)
        if dst is None:
            failures.append(f"{name}: target case missing")
            continue
        src_bones, dst_bones = src["bone_matrices"], dst["bone_matrices"]
        for bone, src_matrix in src_bones.items():
            dst_matrix = dst_bones.get(bone)
            if dst_matrix is None:
                failures.append(f"{name}/{bone}: target bone missing")
                continue
            totals["bones"] += 1
            pos, angle, axis = matrix_metrics(src_matrix, dst_matrix)
            if pos > position_tolerance or angle > rotation_tolerance or axis > rotation_tolerance:
                failures.append(f"{name}/{bone}: pivot {pos:.5g}px, rotation {angle:.5g}deg, "
                                f"axis {axis:.5g}deg")
        src_meshes = {mesh["name"]: mesh for mesh in src.get("geometry_samples", [])}
        dst_meshes = {mesh["name"]: mesh for mesh in dst.get("geometry_samples", [])}
        for mesh_name, mesh in src_meshes.items():
            other = dst_meshes.get(mesh_name)
            if other is None:
                failures.append(f"{name}/{mesh_name}: target mesh missing")
                continue
            other_points = dict(zip(other.get("indices", []), other.get("positions", [])))
            for index, point in zip(mesh.get("indices", []), mesh.get("positions", [])):
                candidate = other_points.get(index)
                if candidate is None:
                    failures.append(f"{name}/{mesh_name}[{index}]: target vertex sample missing")
                    continue
                totals["vertices"] += 1
                error = math.sqrt(sum((point[i] - candidate[i]) ** 2 for i in range(3)))
                if error > vertex_tolerance:
                    failures.append(f"{name}/{mesh_name}[{index}]: geometry {error:.5g}px")
        for object_name, visible in src.get("face_visibility", {}).items():
            if dst.get("face_visibility", {}).get(object_name) != visible:
                totals["visibility"] += 1
                failures.append(f"{name}/{object_name}: face visibility mismatch")
    return totals, failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference")
    parser.add_argument("target")
    parser.add_argument("--position-tolerance", type=float, default=0.05,
                        help="pivot/end position tolerance in editor pixels")
    parser.add_argument("--rotation-tolerance", type=float, default=0.1,
                        help="rotation and bone-axis tolerance in degrees")
    parser.add_argument("--vertex-tolerance", type=float, default=0.05,
                        help="sampled geometry tolerance in editor pixels")
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else None
    args = parser.parse_args(argv)
    totals, failures = compare(read(args.reference), read(args.target),
                               args.position_tolerance, args.rotation_tolerance,
                               args.vertex_tolerance)
    print(f"Compared {totals['bones']} bones, {totals['vertices']} sampled vertices, "
          f"{totals['visibility']} face visibility values")
    if failures:
        print("FAIL: " + str(len(failures)) + " comparison differences")
        for failure in failures[:100]:
            print("  " + failure)
        raise SystemExit(1)
    print("PASS Blender/Mine-imator rig comparison")


if __name__ == "__main__":
    main()
