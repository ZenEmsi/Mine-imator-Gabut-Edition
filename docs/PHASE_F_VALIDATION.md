# Phase F — Blender/Mine-imator comparison harness

## Blender reference capture

`tests/BlenderIceCubeReference.py` registers the extracted Ice Cube Rig 2.1.1
add-on, opens its original `Assets/ice_cube.blend`, and evaluates four repeatable
cases: rest, left arm IK plus pole, left arm FK, and blink/mouth controls. It
writes every evaluated pose-bone matrix, up to 128 deterministic vertex samples
per associated mesh, and visibility for the face objects. Control inputs and
rig-property inputs are stored alongside each case. Run it with Blender 4.5.17
or a compatible installation:

```text
blender --background --factory-startup --python-exit-code 1 \
  --python tests/BlenderIceCubeReference.py -- <addon-dir> <ice_cube.blend> <reference.json>
```

The exporter was run against the installed 2.1.1 source add-on and original
asset. It produced four cases, 434 evaluated pose bones per case, and 20 mesh
sample records per case. This verifies reference capture and does not establish
Mine-imator parity.

## Target capture contract

The native app must export a JSON document with the same top-level `format`,
`unit_scale`, and `cases` fields. Each case must use the same name and inputs as
the reference and provide:

- `bone_matrices`: bone name to row-major 4×4 evaluated matrix in editor units,
  expressed in the same armature-relative space as the Blender pose matrices.
- `geometry_samples`: mesh name, vertex `indices`, corresponding 3D `positions`
  in editor units, and visibility. The sample indices must match Blender's.
- `face_visibility`: face object name to boolean visibility.

Capture from a deterministic, freshly evaluated pose for each case. Do not
compare a pose accumulated from the previous case. Include corresponding source
controller and property input values in `inputs` so failures can be reproduced.

## Comparison

`tests/CompareBlenderRig.py <reference.json> <mine-imator.json>` matches cases,
bones, and mesh samples by name/index. It reports pivot translation error,
rotation angle, largest basis-axis angle, sampled vertex distance, missing
items, and face visibility mismatches. Defaults are 0.05 editor pixels for
positions/vertices and 0.1 degrees for rotation/orientation; pass command-line
overrides when target precision requires a different documented threshold.

The harness was smoke-tested by comparing the Blender reference file to itself:
1,736 bone matrices and 9,420 sampled vertices matched, with no face visibility
mismatches. This validates JSON reading, matching, and metric paths only.

## Phase F status and blocker

The reference exporter and numerical comparator are ready. A Mine-imator target
capture has not been produced. An existing `posebuild/Mine-imator.exe` does run,
but it was built on 2026-12-30 09:47, before the current rig evaluator source
was last changed on 2026-12-31 01:58; it cannot validate this source revision.
There is no CMake cache for this checkout and no Qt 5.15.19 development
installation at the configured `C:\Dev\Qt\5.15.19\install` path (or the
checked `C:\Qt`/`D:\Qt` locations). Thus the current application cannot be
rebuilt here, and a target-side capture hook cannot be compiled into it.

Cross-application differences, end-effector comparisons, and source-vs-target
classification (coordinate conversion, hierarchy, solver, deformation, or
evaluation order) remain pending. Do not call Phase F parity complete until a
build from this source revision emits a target capture and the same cases pass,
or their differences are fixed and rerun.
