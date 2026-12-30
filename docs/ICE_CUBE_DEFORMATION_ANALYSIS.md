# Ice Cube deformation analysis

## Actual mechanism

The rig uses lattice cages and armature skinning together. The audit found dedicated `Body Lattice`, `Head Twist`, `Head Cosmetic Lattice`, left/right arm and leg deformation/cosmetic/bulge cages, finger cages, `Shoulder Deform Lattice`, wrist-rotation lattices, limb bend-fix cages, body bulge/cosmetic cages, head bulge and `Boob Lattice`. Some meshes also have Geometry Nodes, masks, weld, bevel, subdivision or UV projection. Cage modifier order is significant. `UpdateParenting` creates full-weight vertex groups and armature/lattice modifiers in fixed indices; `Bake Rig` applies selected cosmetic lattices and removes unused arm/eyelash variants. This is not simple object scaling.

## Exposed deformation properties

Source properties group into: per-limb upper/lower taper; head/body/eye/limb bulge; breast size/angle; hip and upper/lower body width; body bend shape and bend smoothness; arm/leg scale; jaw shape/strength; teeth curve; eye/mouth depth, bevel and lipstick; eyebrow height/taper; plus body/head squish, shoulder deformation, Minecraft scale and arm/leg stretch/locks. Source bounds/defaults are in `Properties/floats.py` and `Properties/booleans.py`. The complete 552-driver export records each owner, destination path, expression, variable target and transform space in [all_drivers.json](all_drivers.json); the armature-only subset is in [rig_analysis.json](rig_analysis.json). The mesh objects use different cage point weights, so each slider's affected points and response depend on the particular geometry variant.

## Additive/multiplicative and space findings

No single global rule applies: bone transforms propagate hierarchically; Blender Lattice modifiers evaluate cage deformation in object/lattice space; armature modifiers skin by vertex weights; Geometry Nodes and procedural material nodes add separate stages. Several property drivers modify cage points or constraint inputs, making effects potentially nonlinear and interacting. The current captured JSON contains object/modifier inventory but not per-property finite-difference vertex samples. Therefore exact point sets, symmetry, additive versus multiplicative curves, and extreme-value behavior remain unverified. Do not infer them from property names or substitute scale.

## Mine-imator representation and limitations

Current export serializes base mesh triangles with per-corner normals/UVs and normalized bone weights. Lattice cages are projected to bone weights by sampling cage basis functions; the exporter emits a warning that spline constraints/corrective cages are approximated. C++ linearly skins vertices with a matrix palette and builds a 32-segment cubic spine for the torso. Ice Cube head squish gets a native axial transform; shoulder, limb, body bulge/taper, breast/cosmetic lattice behavior and Blender Geometry Nodes are not reproduced as a full lattice evaluator. The target is materially short of source deformation parity.

## Evidence needed to close the gap

For each property, export per-vertex position deltas at 0, mid, max and (where allowed) min, along with cage point displacement and property/driver values. Repeat single-property and selected pairwise cases for every body variant. Store deformation origin, local coordinate axes, symmetry, modifier order and normalized per-point mappings. Compare those samples in the target and add extreme-value stability cases.


## Exposed property to driver destinations

Static cross-reference of the add-on's public property names against the captured 552 object-level driver graph. A destination shows what the source expression writes; a missing direct match does not prove a slider is inert, but means there is no driver variable with that exact property path and requires UI/geometry verification.

| Add-on property | Direct driver destinations / expression |
|---|---|
| `head_taper` | `Head Cosmetic Lattice` → `modifiers["SimpleDeform"].factor` = `head_taper*0.5` |
| `left_arm_taper_upper` | `Left Arm Bulge Lat` → `modifiers["SimpleDeform.001"].factor` = `-left_arm_taper/2`<br>`Left Arm Bulge Lat Finger` → `modifiers["SimpleDeform.001"].factor` = `-left_arm_taper/2` |
| `right_arm_taper_upper` | `Right Arm Bulge Lat` → `modifiers["SimpleDeform.001"].factor` = `-right_arm_taper/2`<br>`Right Arm Bulge Lat Finger` → `modifiers["SimpleDeform.001"].factor` = `-right_arm_taper/2` |
| `left_arm_taper_lower` | `Left Arm Bulge Lat` → `modifiers["SimpleDeform"].factor` = `left_arm_taper/2`<br>`Left Arm Bulge Lat Finger` → `modifiers["SimpleDeform"].factor` = `left_arm_taper/2` |
| `right_arm_taper_lower` | `Right Arm Bulge Lat` → `modifiers["SimpleDeform"].factor` = `right_arm_taper/2`<br>`Right Arm Bulge Lat Finger` → `modifiers["SimpleDeform"].factor` = `right_arm_taper/2` |
| `left_leg_taper_upper` | `Left Leg Bulge Lat` → `modifiers["SimpleDeform.001"].factor` = `-left_leg_taper/2` |
| `right_leg_taper_upper` | `Right Leg Bulge Lat` → `modifiers["SimpleDeform.001"].factor` = `-right_leg_taper/2` |
| `left_leg_taper_lower` | `Left Leg Bulge Lat` → `modifiers["SimpleDeform"].factor` = `left_leg_taper/2` |
| `right_leg_taper_lower` | `Right Leg Bulge Lat` → `modifiers["SimpleDeform"].factor` = `right_leg_taper/2` |
| `head_bulge` | No direct exact-name driver target in this capture; see note above. |
| `eye_bulge` | No direct exact-name driver target in this capture; see note above. |
| `body_bulge` | No direct exact-name driver target in this capture; see note above. |
| `left_arm_bulge` | No direct exact-name driver target in this capture; see note above. |
| `right_arm_bulge` | No direct exact-name driver target in this capture; see note above. |
| `left_leg_bulge` | No direct exact-name driver target in this capture; see note above. |
| `right_leg_bulge` | No direct exact-name driver target in this capture; see note above. |
| `breast_size` | No direct exact-name driver target in this capture; see note above. |
| `breast_angle` | No direct exact-name driver target in this capture; see note above. |
| `hip` | No direct exact-name driver target in this capture; see note above. |
| `upper_body_width` | `Ice Cube` → `pose.bones["Left Arm POS Correction"].constraints["Transformation.001"].influence` = `upper_body_width`<br>`Ice Cube` → `pose.bones["Right Arm POS Correction"].constraints["Transformation.001"].influence` = `upper_body_width`<br>`Ice Cube` → `pose.bones["Left Arm POS Correction"].constraints["Transformation.002"].influence` = `-upper_body_width`<br>`Ice Cube` → `pose.bones["Right Arm POS Correction"].constraints["Transformation.002"].influence` = `-upper_body_width` |
| `lower_body_width` | No direct exact-name driver target in this capture; see note above. |
| `body_bend_shape` | `Ice Cube` → `pose.bones["Body Bendy"].bbone_easeout` = `body_bend_shape*.4`<br>`Ice Cube` → `pose.bones["Body Bendy"].bbone_easein` = `body_bend_shape*.4` |
| `bend_smoothness` | `Ice Cube` → `pose.bones["Left Leg Tweak 3"].constraints["Transformation.002"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Left Leg Tweak 3"].constraints["Transformation.001"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Left Leg Tweak 4"].constraints["Transformation"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Leg Tweak 3"].constraints["Transformation.001"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Leg Tweak 3"].constraints["Transformation.002"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Leg Tweak 4"].constraints["Transformation"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Left Arm Tweak 3"].constraints["Transformation.001"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Left Arm Tweak 3"].constraints["Transformation.002"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Left Arm Tweak 4"].constraints["Transformation"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Arm Tweak 4"].constraints["Transformation"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Arm Tweak 3"].constraints["Transformation.001"].influence` = `bend_smoothness`<br>`Ice Cube` → `pose.bones["Right Arm Tweak 3"].constraints["Transformation.002"].influence` = `bend_smoothness`<br>`Left Arm Deform Lat` → `modifiers["Lattice"].strength` = `1-bend_smoothness`<br>`Left Leg Deform Lat` → `modifiers["Lattice"].strength` = `1 - bend_smoothness`<br>`Right Arm Deform Lat` → `modifiers["Lattice"].strength` = `1-bend_smoothness`<br>`Right Leg Deform Lat` → `modifiers["Lattice"].strength` = `1 - bend_smoothness` |
| `arm_scale` | `Ice Cube` → `pose.bones["Left Arm Scale Internal"].constraints["Transformation"].influence` = `arm_scale`<br>`Ice Cube` → `pose.bones["Right Arm Scale Internal"].constraints["Transformation"].influence` = `arm_scale` |
| `leg_scale` | `Ice Cube` → `pose.bones["Left Leg Scale"].constraints["Transformation"].influence` = `leg_scale`<br>`Ice Cube` → `pose.bones["Right Leg Scale"].constraints["Transformation"].influence` = `leg_scale` |
| `jaw_shape` | `Ice Cube` → `pose.bones["Jaw Left Bendy"].bbone_easeout` = `jaw_shape*2.3`<br>`Ice Cube` → `pose.bones["Jaw Right Bendy"].bbone_easeout` = `jaw_shape*2.3` |
| `jaw_strength` | `Ice Cube` → `pose.bones["Jaw"].constraints["Copy Location"].influence` = `jaw_strength` |
| `teeth_curve` | `Teeth` → `modifiers["Teeth Curve"].angle` = `teeth_curve*1.2` |
| `eye_depth` | No direct exact-name driver target in this capture; see note above. |
| `mouth_depth` | No direct exact-name driver target in this capture; see note above. |
| `inner_mouth_depth` | No direct exact-name driver target in this capture; see note above. |
| `lipstick_thickness` | No direct exact-name driver target in this capture; see note above. |
| `bevel_mouth_strength` | No direct exact-name driver target in this capture; see note above. |
| `eye_bevel` | `Head` → `modifiers["Bevel"].width` = `eye_bevel*0.005` |
| `blush_strength` | `Blush` → `modifiers["Weld"].show_viewport` = `0 if blush_strength else 1`<br>`Blush` → `modifiers["Weld"].show_render` = `0 if blush_strength else 1` |
| `left_tear` | `Tears.001` → `hide_viewport` = `not face_rig if tear else 1`<br>`Tears.001` → `hide_render` = `not face_rig if tear else 1` |
| `right_tear` | `Tears` → `hide_viewport` = `not face_rig if tear else 1`<br>`Tears` → `hide_render` = `not face_rig if tear else 1` |
| `fluid_face_strength` | `Ice Cube` → `pose.bones["Right Eye Upper 2"].constraints["Copy Location"].influence` = `fluid_face_strength*.4`<br>`Ice Cube` → `pose.bones["Right Eye Upper 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Upper"].constraints["Transformation.003"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Upper"].constraints["Transformation.002"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Upper"].constraints["Copy Location"].influence` = `fluid_face_strength*.4`<br>`Ice Cube` → `pose.bones["Right Eye Upper"].constraints["Transformation.001"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Middle 1"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Middle 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Lower"].constraints["Transformation.003"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Lower"].constraints["Transformation.002"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Lower"].constraints["Transformation.001"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Lower 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Upper 2"].constraints["Copy Location"].influence` = `fluid_face_strength*.4`<br>`Ice Cube` → `pose.bones["Left Eye Upper 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Upper"].constraints["Transformation.003"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Upper"].constraints["Transformation.002"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Upper"].constraints["Copy Location"].influence` = `fluid_face_strength*.4`<br>`Ice Cube` → `pose.bones["Left Eye Upper"].constraints["Transformation.001"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Middle 1"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Middle 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Lower"].constraints["Transformation.003"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Lower"].constraints["Transformation.002"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Lower"].constraints["Transformation.001"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Lower 2"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Left Eye Internal"].constraints["Transformation"].influence` = `fluid_face_strength`<br>`Ice Cube` → `pose.bones["Right Eye Internal"].constraints["Transformation"].influence` = `fluid_face_strength` |
| `shoulder_deform` | `Body Lattice` → `modifiers["Lattice"].strength` = `shoulder_deform` |

### Expression variable labels`n`nThe upper/lower taper properties each target separate Simple Deform factors. Some driver variable identifiers are abbreviated (for example, `left_arm_taper`) while their target `data_path` points to the public `left_arm_taper_upper` or `_lower` property. Porting must preserve the variable target and destination expression, not match on the variable label alone.

