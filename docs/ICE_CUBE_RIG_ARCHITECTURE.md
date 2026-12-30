# Ice Cube Rig 2.1.1 architecture

## Verified source and installation

The original archive contains the Blender extension package `ice_cube_rig`, declared version 2.1.1 with Blender minimum 4.2. The package uses Blender Python APIs (`bpy`, `mathutils`, `bpy_extras`) and Python standard library. The add-on was installed and enabled in Blender 4.5.17; the Ice Cube panels, Face Settings, Body Settings, Bone Collections, and rig creation operator were verified in the UI. The original `Assets/ice_cube.blend` was opened after enabling the add-on.

Source modules inspected: `Operators` (append, bake, IK snapping, parenting, reset, save, update and utility actions), `Panels` (rig, workflow, style, bone collections, parenting and add menu), `Properties` (booleans, enumerators, floats, pointers, strings), and package utilities/constants/icons/previews/selectors. `append.py` appends the 10px, 14px or standard rig assets; `bake_rig.py` removes unused variant collections and applies selected cosmetic lattices; `parenting.py` adds armature and lattice modifiers to rig collections. The add-on also includes update/skin-download code that may access the network when those operators are invoked; rig evaluation itself uses no third-party dependency.

## Actual reference rig

The source project has armature `Ice Cube`, rig ID `Ice_Cube_v2_Remake`, 434 bones, 51 nested bone collections, 181 scene objects and 249 armature drivers (plus 303 drivers on 91 other scene objects; 552 total across 92 owners). Its pose constraints include Transform, Copy Rotation, Copy Location, Copy Transforms, Child Of, Stretch To, Copy Scale, limits, Armature, Damped Track, IK and Spline IK. Full per-bone details are in [ICE_CUBE_BONE_HIERARCHY.md](ICE_CUBE_BONE_HIERARCHY.md). The complete 552-driver inventory across armature, mesh, lattice and accessory objects is [all_drivers.json](all_drivers.json).

The visible rig is a controller graph layered over a deform skeleton. Arm and leg controls have separate FK, IK, tweak, fingers, end-lock/roll and internal chains. The body has bend and tweak controls; the face has panel, eye, blink, mouth, emotion, teeth and tongue controls. Collections separate user-facing groups from hidden solver/deformation bones and switch visibility according to properties. Bone display shapes do not define behavior; constraints and drivers do.

## Mesh and deformation stack

The reference is not a single skinned mesh. It contains alternative Steve/Alex/thin arms, 3×3/4×3/4×4 finger variants, outer layers, face parts and accessories. Visible body/head/limb meshes combine armature deformation with Blender lattice modifiers, some Geometry Nodes, bevel/subdivision/weld and masks. Lattice objects cover head twist/cosmetics, arm/leg bend, bulge and cosmetics, body bend/bulge/cosmetics, shoulder and wrist/ankle correction, and breast correction. The standard bake operation applies selected cosmetic lattices and deletes unused variant meshes.

## Evaluation model

The armature pose is evaluated through Blender constraints and 249 drivers. Many drivers read object custom properties; others read local bone transforms. Visibility collections are also updated by properties. UI fields therefore describe inputs, not a complete standalone evaluator. The dependencies are explicit in the JSON report as driver expressions/targets and constraint targets/spaces.

## Evidence and limits

The probe moved and rotated every selected custom-shaped or named controller candidate independently, then compared all evaluated pose-bone matrices. It did not exhaustively combine the 256 candidates or keyframe every control. Source-defined panels and operators were verified in the installed Blender UI, and direct driver/IK tests confirmed that controls feed the evaluated rig. The controller perturbation table is in [ICE_CUBE_CONTROLLER_BEHAVIOR.md](ICE_CUBE_CONTROLLER_BEHAVIOR.md). Do not treat an untested expression, extreme slider value or interaction as visually equivalent in Mine-imator.


## Add-on property catalog

All 104 `Object` properties registered by Ice Cube Rig 2.1.1, read from Blender RNA after registering the add-on. Range is the property hard range where defined; enums and pointers use their declared type and default.

| Property | Type | Default | Range | Description |
|---|---|---|---|---|
| `advanced_mode` | BOOLEAN | false | — | — |
| `arm_scale` | FLOAT | 0 | 0 to 1 | — |
| `arm_type` | ENUM | 1 | — | — |
| `bend_smoothness` | FLOAT | 0 | -0.1 to 1 | — |
| `bevel_mouth_strength` | FLOAT | 0 | 0 to 1 | — |
| `bevel_toggle_render` | BOOLEAN | false | — | Enables bevel in the render |
| `bevel_toggle_viewport` | BOOLEAN | false | — | Enables bevel in the viewport |
| `blink_position` | FLOAT | 0.2 | 0 to 0.5 | — |
| `blush_strength` | FLOAT | 0 | 0 to 1 | — |
| `body_bend_shape` | FLOAT | 1 | 0 to 1 | — |
| `body_bulge` | FLOAT | 0 | 0 to 1 | — |
| `body_squish` | BOOLEAN | false | — | — |
| `breast_angle` | FLOAT | 0 | 0 to 1.5 | — |
| `breast_size` | FLOAT | 0 | 0 to 1.5 | — |
| `cartoon_mouth` | BOOLEAN | false | — | — |
| `emotion_anger` | BOOLEAN | false | — | — |
| `emotion_eye_line_L` | BOOLEAN | false | — | — |
| `emotion_eye_line_R` | BOOLEAN | false | — | — |
| `emotion_eye_point_L` | BOOLEAN | false | — | — |
| `emotion_eye_point_R` | BOOLEAN | false | — | — |
| `emotion_eye_shape` | ENUM | 0 | — | — |
| `emotion_eye_shocked_L` | BOOLEAN | false | — | — |
| `emotion_eye_shocked_R` | BOOLEAN | false | — | — |
| `emotion_eyebags` | BOOLEAN | false | — | — |
| `emotion_eyebrow_line_L` | BOOLEAN | false | — | — |
| `emotion_eyebrow_line_R` | BOOLEAN | false | — | — |
| `emotion_eyebrow_line_U_L` | BOOLEAN | false | — | — |
| `emotion_eyebrow_line_U_R` | BOOLEAN | false | — | — |
| `emotion_eyebrow_point_L` | BOOLEAN | false | — | — |
| `emotion_eyebrow_point_R` | BOOLEAN | false | — | — |
| `emotion_eyebrow_shocked_L` | BOOLEAN | false | — | — |
| `emotion_eyebrow_shocked_R` | BOOLEAN | false | — | — |
| `eye_bevel` | FLOAT | 0 | 0 to 1 | — |
| `eye_bulge` | FLOAT | 0 | 0 to 1 | — |
| `eye_depth` | FLOAT | 0 | 0 to 1 | — |
| `eye_toggle` | BOOLEAN | true | — | — |
| `eyebrow_height` | FLOAT | 0 | -1 to 1 | — |
| `eyebrow_taper` | FLOAT | 0 | -1 to 1 | — |
| `eyelashes` | ENUM | 1 | — | — |
| `eyelashes_lower` | ENUM | 1 | — | — |
| `eyetracker` | BOOLEAN | false | — | — |
| `face_rig` | BOOLEAN | true | — | — |
| `fluid_face_strength` | FLOAT | 0 | 0 to 1 | — |
| `global_head_rotation` | BOOLEAN | false | — | — |
| `head_bulge` | FLOAT | 0 | 0 to 1 | — |
| `head_squish` | BOOLEAN | false | — | — |
| `head_taper` | FLOAT | 0 | 0 to 1 | — |
| `hip` | FLOAT | 0 | 0 to 2 | — |
| `ik_fk_keyframe` | BOOLEAN | false | — | Turns on keyframing for the IK FK conversion buttons |
| `inner_mouth_depth` | FLOAT | 1 | 0 to 1 | — |
| `jaw_shape` | FLOAT | 0 | 0 to 1 | — |
| `jaw_strength` | FLOAT | 0.3 | 0 to 1 | — |
| `left_arm_IK_parent` | ENUM | root | — | — |
| `left_arm_bulge` | FLOAT | 0 | 0 to 1 | — |
| `left_arm_ik` | FLOAT | 0 | 0 to 1 | — |
| `left_arm_stretch` | FLOAT | 0 | 0 to 1 | — |
| `left_arm_taper_lower` | FLOAT | 0 | -1 to 1 | — |
| `left_arm_taper_upper` | FLOAT | 0 | -1 to 1 | — |
| `left_arm_wrist_lock` | FLOAT | 0 | 0 to 1 | — |
| `left_fingers` | BOOLEAN | false | — | — |
| `left_leg_IK_parent` | ENUM | root | — | — |
| `left_leg_ankle_lock` | FLOAT | 1 | 0 to 1 | — |
| `left_leg_bulge` | FLOAT | 0 | 0 to 1 | — |
| `left_leg_ik` | FLOAT | 1 | 0 to 1 | — |
| `left_leg_stretch` | FLOAT | 1 | 0 to 1 | — |
| `left_leg_taper_lower` | FLOAT | 0 | -1 to 1 | — |
| `left_leg_taper_upper` | FLOAT | 0 | -1 to 1 | — |
| `left_tear` | FLOAT | 0 | 0 to 1 | — |
| `left_thumbfill` | BOOLEAN | false | — | — |
| `leg_scale` | FLOAT | 0 | 0 to 1 | — |
| `lipstick` | BOOLEAN | false | — | — |
| `lipstick_thickness` | FLOAT | 0 | 0 to 2 | — |
| `lock_limb_rotation` | BOOLEAN | true | — | Allows the arms/legs to rotate freely in FK mode, WILL cause issues with IK/FK conversion! |
| `lower_body_width` | FLOAT | 0 | -1 to 1 | — |
| `minecraft_accurate_scaling` | BOOLEAN | true | — | Scales the rig to fit to most minecraft scenes! |
| `mouth_depth` | FLOAT | 0 | -0.65 to 1 | — |
| `mouth_toggle` | BOOLEAN | true | — | — |
| `o_mouth_shape` | BOOLEAN | false | — | — |
| `performance_mode` | ENUM | 2 | — | — |
| `responsive_bone_layers` | BOOLEAN | true | — | Allows bone layers to respond to changes in the rig |
| `right_arm_IK_parent` | ENUM | root | — | — |
| `right_arm_bulge` | FLOAT | 0 | 0 to 1 | — |
| `right_arm_ik` | FLOAT | 0 | 0 to 1 | — |
| `right_arm_stretch` | FLOAT | 0 | 0 to 1 | — |
| `right_arm_taper_lower` | FLOAT | 0 | -1 to 1 | — |
| `right_arm_taper_upper` | FLOAT | 0 | -1 to 1 | — |
| `right_arm_wrist_lock` | FLOAT | 0 | 0 to 1 | — |
| `right_fingers` | BOOLEAN | false | — | — |
| `right_leg_IK_parent` | ENUM | root | — | — |
| `right_leg_ankle_lock` | FLOAT | 1 | 0 to 1 | — |
| `right_leg_bulge` | FLOAT | 0 | 0 to 1 | — |
| `right_leg_ik` | FLOAT | 1 | 0 to 1 | — |
| `right_leg_stretch` | FLOAT | 1 | 0 to 1 | — |
| `right_leg_taper_lower` | FLOAT | 0 | -1 to 1 | — |
| `right_leg_taper_upper` | FLOAT | 0 | -1 to 1 | — |
| `right_tear` | FLOAT | 0 | 0 to 1 | — |
| `right_thumbfill` | BOOLEAN | false | — | — |
| `round_jaw` | BOOLEAN | false | — | — |
| `shoulder_deform` | BOOLEAN | false | — | — |
| `teeth_bool` | BOOLEAN | true | — | — |
| `teeth_curve` | FLOAT | 0 | 0 to 1 | — |
| `texture_deform` | BOOLEAN | false | — | — |
| `tongue` | BOOLEAN | false | — | — |
| `upper_body_width` | FLOAT | 0 | -1 to 1 | — |

