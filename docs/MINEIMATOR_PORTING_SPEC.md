# Mine-imator porting specification

## Existing target architecture

The importer lives in `CppProject/BlenderRig.py` (run by Blender in a background `QProcess`) and `CppProject/BlenderRig.cpp` (native app integration and skinning), with matrix/palette logic in `BlenderPose.hpp` and rig control logic in `BlenderControls.hpp`. It emits format-38 project timeline JSON plus `MIR1` binary mesh/skin data. A root timeline stores the armature world matrix; each bone is a native child timeline carrying a parent-relative rest matrix and `rig_index`. The binary starts with `MIR1`, a bone count, 16 float bind matrices per bone, then per-corner position, normal, UV and bone weights. The reader validates indices, IDs, parents, matrix values and normalized weight totals. Textures are staged with the import snapshot for undo/redo.

## Coordinate and transform convention

Blender and Mine-imator are both Z-up in this path. Export scales translations by **16 editor units per Blender unit** and leaves axis orientation unchanged. Matrix arrays are serialized column-major. Native `Matrix::operator*` is application order; in conventional column-vector notation, the timeline world matrix is parent × relative rest × translation × rotation × scale. Blender rotation channels map to Mine-imator degree channels as YXZ Euler with opposite signs, using the tested matrix helper. Rest basis includes bone roll; parent inheritance flags encode connected joints, local-location policy, disabled rotation inheritance and Blender inherit-scale modes. `BlenderPose.hpp` has FULL/NONE/AVERAGE/NONE_LEGACY/FIX_SHEAR/ALIGNED handling. Negative/mirrored armature determinants warn because rotation handles can reverse.

Handedness is not flipped by the current exporter: axis basis is retained, and unit conversion only scales translation. There is no quaternion timeline serialization; current animation transforms use native Euler channels and keyframe interpolation. A non-uniform scale under sheared parent can require a full affine matrix that three scale channels cannot represent. Singular/reflected and some shear cases remain limitations in `docs/BlenderPose.md`.

## Timeline, project and rendering path

The importer creates normal timeline objects with native IDs, parent links, a cube template, animated flag, rest transform, frame-0 keyframe record and inheritance settings. Bone controls are normal editable timelines. Runtime C++ calls the exported `blender_begin`, `blender_pose`, `blender_buffer` and `blender_release` bridge; it rebuilds the skinned vertex buffer only when pose/root changes. The generated mesh uses native vertex-buffer position, normal and UV calls. Save/serialization and undo restore the packed import snapshot and texture resource through the project's existing object serialization; there is no separate `.blend` runtime dependency after import.

## Current evaluator

The target evaluates control transforms from timeline matrices, creates a skin palette, solves supported two-segment IK using a pole vector, supports stretch, and maps selected facial controls. It builds a cubic 32-sample torso bend and a small joint smoothing region. The evaluated rig is derived from current timeline matrices on each dirty pose update, rather than advancing a solver state per frame. The current profile stores mode values for discrete IK/FK choice; it does not reproduce Blender's entire constraints/drivers graph.

## Parity requirements

1. Keep the native timeline hierarchy and frame evaluator; use matrices as the shared rest/pose contract.
2. Preserve source bone names, parent spaces, rest pivots, roll, inherit flags and collection/control mapping.
3. Add property/driver evaluation in deterministic order from the frame's full timeline state. Never accumulate deformation from the prior frame.
4. Model every source IK/FK end target, pole, parent-space switch, lock and stretch input; source snap operators currently show measurable residuals in independent stress tests, so compare against both source and target behavior instead of claiming parity.
5. Replace projected cage weights with a mathematically matched deformation representation where feasible. Preserve control points/weights, origin and modifier order.
6. Import all face source meshes/material/texture and expression dependencies with editable/keyframeable native controls.

## Reproducible comparison contract

A test case must record Blender frame, controller channels, property values, parent-space enum, bind/rest matrices, evaluated bone matrices, endpoints and sampled geometry. The target gets equivalent native channels at the identical frame. Compare bone translation, quaternion angular difference, pivot/end position, normal orientation, vertex positions and face visibility/texture. Report coordinate, hierarchy, solver, deformation, interpolation or evaluation-order failures separately. Existing `tests/BlenderPose.py` validates matrix/endpoint/skinning transforms on synthetic inheritance cases with 0.0002 threshold, but it is not a parity test for the Ice Cube constraints, drivers, lattices or face.

## Phase C source audit

### Project and object model

Mine-imator is split between `GmProject` GML (timeline/editor actions, project load/save, render traversal) and `CppProject` native C++ (matrix engine, generated GML bridge, import process, skinning and graphics buffers); `CppGen` generates native bindings from the GML project. `AGENTS.md` identifies `CppProject` as the final application implementation. An imported Blender armature is represented as a root cube timeline (`rig_index=-1`) with a child timeline per bone (`rig_index=0..N-1`), preserving source bone names and parent IDs. Rig metadata travels on the root; rest matrix, rig flags, length, control wire, mode and per-bone transforms travel on timelines. The bone timeline's cube is an editor/picking proxy. The displayed character surface comes from the custom native skinned buffer.

### Coordinate conversion and matrix evaluation

`BlenderRig.py::convert()` scales only matrix translation by 16; Blender and Mine-imator use the same Z-up basis on this path. It does not swap axes or reflect handedness. `flat()` transposes the Blender matrix before flattening to the serialized column-major list. The root rest is the armature object `matrix_world`; for each bone the exported local rest is `parent.matrix_local.inverted() @ bone.matrix_local` when hierarchy preservation is enabled. The binary bind matrices are inverse armature-space rest matrices. `rig_flags` encodes connected-bone translation, local-location behavior, inherited rotation and Blender inherit-scale modes.

The native matrix is a 4×4 column-major GPU matrix. The timeline evaluator constructs a local basis from position, rotation and scale, then propagates it through the parent frame. In conventional column-vector notation the normal pose is `parentWorld × relativeRest × T × R × S`. The Blender-specific path replaces parent frame construction and connected-bone position handling via `blender_frame`, `blender_basis` and `blender_apply`. The normal matrix is used for skinned normals. No quaternion animation channel is serialized: native keyframes store Euler degree channels. `BlenderPose.md` documents the mapped Blender YXZ order with sign-reversed channels.

Root transforms with negative determinant issue an import warning because they may reverse rotation handles. Three scale channels cannot encode every affine result under shear, and singular matrices have fallback paths; `BlenderPose.md` lists unsupported combinations.

### Timeline and animation evaluation

Each timeline owns a sorted keyframe list, typed channel values, defaults and parent/child links. On a seek or playback marker, `tl_update_values()` finds the current/next keyframes from the marker, computes normalized progress, applies the selected transition/easing (including a Bezier transition), then evaluates enabled channels. `tl_value_interpolate()` linearly interpolates ordinary numeric channels; colors use color interpolation, integer-only fields floor to whole values, and discrete/object/boolean fields hold the start value until the next key. Loop-region evaluation wraps between keyframes in the seamless region. The value cache is gated by matching keyframe identities, playback start time and update flags; it does not advance the rig solver by integrating prior frames. Transform values feed `tl_update_transform()` and then the recursive render traversal.

`rig_collect_pose()` visits every indexed bone timeline and submits its evaluated matrix and solver mode to `blender_pose()`. At buffer time, C++ computes `inverse(rootWorld) × evaluatedBoneWorld × inverseBind`, calls `BlenderControls::evaluate()`, creates normal matrices and emits weighted positions/normals/UVs. A new buffer is made only when a pose matrix or root world matrix changes. This architecture supports arbitrary frame scrubbing by recomputing from timeline values; it does not itself import Blender Actions, NLA strips, arbitrary drivers or Blender constraint stacks.

### Project serialization and undo/redo

`project_save_timeline.gml` stores rig rest/index/flags/armature-rest, control metadata, solver, wire and skin/metadata fields alongside the regular timeline. It also serializes that timeline's keyframe list and per-key values. `project_load_timeline.gml` rebuilds the rig fields, native values and keyframes; parent IDs are resolved through the project's regular save-ID tree. Thus transforms and animation live in the native project after import.

`BlenderRig.cpp::assemble()` checks project format 38, rig version 1, root/bone index order, parent IDs, unique IDs, rest matrices and `MIR1` payload counts/weights. Import uses a temporary directory and stages texture files. The importer snapshot includes the native `import.miobject`; `stageTextures()` embeds/restores packed PNG bytes so undo can restore the imported object and its resources. General timeline/keyframe edits use Mine-imator's history save/restore path. The code establishes a serialization/undo route; this Phase C source inspection did not perform a complete UI save-close-reopen or undo-redo session.

### Rendering and mesh representation

The root timeline is intercepted by `render_world_tl.gml`. Outside picking, it calls `blender_begin`, recursively supplies the bone pose, supplies the root matrix, asks C++ for `blender_buffer`, then renders that buffer through the normal world shape path. C++ writes triangle-list vertex positions, normals and UVs into the renderer's vertex buffer. Materials/textures are staged as project resources; the import UI can omit associated meshes, material references, textures, hierarchy or armature world transforms. Blender Geometry Nodes and procedural materials are not evaluated as Blender nodes at runtime.

### Reproducible transform test cases

`tests/BlenderPose.py` creates Blender fixtures with a four-bone chain and weighted three-vertex mesh, exports them through the actual `BlenderRig.py`, compiles the actual native matrix methods plus `BlenderPose.hpp`, and compares native output against Blender. The fixture set covers FULL, NONE, AVERAGE, NONE_LEGACY, disabled inherited rotation, parent-space location, FIX_SHEAR and ALIGNED modes. Each mode runs 64 channel poses, including parent/object transforms, nonuniform scale, connected-bone stale translation, repeated edits/reset and skin vertex checks. The documented per-metric threshold is 0.0002; the harness compares matrix entries, heads/tails, normalized axes and skinned vertices.

The existing harness was executed with Blender 4.5.17 and the Visual Studio 2022 Community x64 compiler environment. It passed all **512 fixture poses and 2,048 bone matrices**. Maximum errors by inheritance case are below (matrix in editor pixels; all other position/skin values in Blender units):

| Mode | Matrix | Head | Tail | Axis | Skinned vertex |
|---|---:|---:|---:|---:|---:|
| FULL | 7.63e-6 | 5.33e-7 | 5.40e-7 | 3.00e-7 | 5.62e-7 |
| NONE | 7.63e-6 | 5.71e-7 | 5.15e-7 | 3.35e-7 | 4.69e-7 |
| AVERAGE | 6.91e-6 | 5.61e-7 | 5.72e-7 | 3.21e-7 | 4.81e-7 |
| NONE_LEGACY | 4.77e-6 | 3.82e-7 | 5.46e-7 | 3.00e-7 | 5.23e-7 |
| PARENT_LOC | 7.63e-6 | 5.73e-7 | 5.84e-7 | 2.85e-7 | 5.99e-7 |
| NO_ROT | 7.63e-6 | 5.84e-7 | 5.59e-7 | 3.63e-7 | 7.63e-7 |
| FIX_SHEAR | 5.72e-6 | 4.46e-7 | 5.13e-7 | 3.82e-7 | 6.53e-7 |
| ALIGNED | 7.63e-6 | 5.33e-7 | 5.60e-7 | 3.42e-7 | 7.28e-7 |

Every metric is below the test's 0.0002 threshold. This confirms the tested matrix/inheritance conversion and linear skinning path. It does not test Ice Cube's actual constraints, full driver graph, deformation properties, facial results, full application rendering or project save/reopen; those require separate fixtures and end-to-end tests.

## Phase C findings for the port

- Keep source pivots and hierarchy in the rest matrix; do not derive pivots from mesh bounds.
- Keep axes and handedness as-is and multiply translations by 16 exactly once.
- Treat each timeline evaluation as an absolute pose at a requested frame; do not accumulate deformation across playback direction.
- Preserve source parent/connected/inherit-scale flags and source Euler mapping; use full matrices only where native timeline channels cannot express the affine result.
- Skin with inverse bind matrices and normalized weights, and compare normals as well as vertex positions.
- The Phase D branch added a static 0–1 IK/FK Blend setting and per-limb parent/lock/stretch inputs. Phase E now routes these and limb mode through native timeline keyframe values; application-level playback and persistence still need validation.
- A passing synthetic matrix test is necessary for transform compatibility but is not proof of Ice Cube behavioral parity.


## Phase D implementation status

### Implemented in this pass

- Exported every non-hidden custom-shape controller from the real Ice Cube asset. The Blender 4.5.17 export fixture reports **256 source controls and 256 exported transform controls**, retaining source bone names, parent IDs, rest matrices, and wire geometry. Advanced controls stay behind the existing `Controls: All` toggle.
- Added an `Auto / FK / IK / Blend` limb mode. The Blend meter accepts a continuous 0–1 value, drives the native two-segment solve, and blends FK and IK matrices using translation interpolation, quaternion slerp, and scale interpolation. The source float default is preserved.
- Exported each limb's actual Child Of parent targets and inverse matrices, current parent enum, stretch value, wrist/ankle lock value, and Copy Rotation target. Added native parent-space selection with the constraint offset, end-lock mixing, and source 0–1 stretch influence.
- Fixed facial mesh recognition: the source's hidden `Head Faceless` object is a rig marker and does not need to be in the visible associated-mesh list. The original asset now exports its face meshes and **44 facial transform mappings**.
- Increased the invisible wire pick radius to 12 px for both click selection and direct drag.

### Verification and remaining limits

The real source asset test passed: add-on 2.1.1 registered, `Assets/ice_cube.blend` opened, four limb chains exported, parent-space counts were 5/5/4/4 with 16-value inverse matrices, lock defaults were 0/0/1/1, and face mappings were present. The generic Blender exporter fixture also passed its 34 single-bone skin rotation cases and the added source-control export check.

`tests/BlenderControls.cpp` now includes assertions for 50% IK/FK blend, partial stretch, parent-space selection and inverse offset, and end-lock rotation. I could not run this native test or build Mine-imator here: this checkout has no `build-release`, CMake, Qt development kit, or Qt libraries. The GML UI/save path and full application rendering therefore remain unverified in a native build.

Phase D is not yet fully complete. Pose-preserving IK↔FK conversion is not implemented. The 44 source facial mappings are exported, but emotion toggles, texture/visibility drivers, all customization properties, and source-equivalent lattice deformation are not reconstructed. The current evaluator still approximates some parent offsets/shear and body bend. Keep these rows Partial or Missing in the compatibility matrix until matched source-vs-target pose tests pass.

## Phase E animation compatibility status

Imported bone/controller timelines use Mine-imator's regular transform channels and keyframe system. Five rig channels were added to that same system: discrete limb mode and parent space, plus continuous blend, lock, and stretch at 0.001 channel precision. The existing timeline evaluator applies the same transition/easing, seek, copy/duplicate, save, and reload paths to those values. The solver receives the values sampled at the current timeline position and reevaluates from the supplied absolute bone matrices. `tests/RigTimelineChannels.py` checks channel schema and packed mode/parent combinations; `tests/BlenderControls.cpp` has an A→B→A solver sequence check.

Phase E implementation is present in source. CppGen converted the changed GML successfully; the timeline schema test, real-source exporter, generic exporter, 512-pose Blender matrix test, and a standalone MSVC test of the packed rig mode decoder passed. The full C++ solver test and Mine-imator build cannot run because the Qt 5.15.19 headers and libraries are absent. Scrubbing, playback, UI visibility switching, copy/duplicate, and project save/reopen have not been exercised end to end in Mine-imator. Keep animation compatibility Partial until those native tests pass.
