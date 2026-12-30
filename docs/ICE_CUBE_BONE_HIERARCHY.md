# Ice Cube 2.1.1 bone hierarchy

Source: `ice_cube.blend`, armature `Ice Cube` (`rig_id=Ice_Cube_v2_Remake`), Blender 4.5.17 LTS. This is a machine-derived inventory of **434 bones**. Coordinates and rest matrices are in Blender armature space; roll is radians. The linked JSON includes full 4×4 local matrices, all constraint fields, custom-shape data, and the six-axis perturbation results.

## Collection tree
- `Ice Cube` — parent `root`; visible=True; members=1
- `Head` — parent `Ice Cube`; visible=True; members=2
- `Left Arm` — parent `Ice Cube`; visible=True; members=2
- `Right Arm` — parent `Ice Cube`; visible=True; members=2
- `Body` — parent `Ice Cube`; visible=True; members=4
- `Left Leg` — parent `Ice Cube`; visible=True; members=1
- `Right Leg` — parent `Ice Cube`; visible=True; members=1
- `Internal` — parent `Ice Cube`; visible=False; members=178
- `Left Arm FK` — parent `Left Arm`; visible=True; members=2
- `Left Arm IK` — parent `Left Arm`; visible=False; members=4
- `Left Arm Tweak` — parent `Left Arm`; visible=False; members=6
- `Left Arm Fingers` — parent `Left Arm`; visible=False; members=7
- `Left Finger Tweaks` — parent `Left Arm Fingers`; visible=False; members=0
- `Right Arm FK` — parent `Right Arm`; visible=True; members=2
- `Right Arm IK` — parent `Right Arm`; visible=False; members=4
- `Right Arm Tweak` — parent `Right Arm`; visible=False; members=6
- `Right Arm Fingers` — parent `Right Arm`; visible=False; members=7
- `Right Finger Tweaks` — parent `Right Arm Fingers`; visible=False; members=0
- `Body Tweak` — parent `Body`; visible=False; members=3
- `Shoulders` — parent `Body`; visible=True; members=2
- `Left Leg Tweak` — parent `Left Leg`; visible=False; members=6
- `Left Leg IK` — parent `Left Leg`; visible=True; members=5
- `Left Leg FK` — parent `Left Leg`; visible=False; members=3
- `Right Leg Tweak` — parent `Right Leg`; visible=False; members=6
- `Right Leg IK` — parent `Right Leg`; visible=True; members=5
- `Right Leg FK` — parent `Right Leg`; visible=False; members=3
- `Eyes` — parent `Facial`; visible=True; members=11
- `MiscEyes` — parent `Facial`; visible=True; members=9
- `MouthBones` — parent `Facial`; visible=True; members=5
- `Facial Panel` — parent `Facial`; visible=True; members=9
- `Blink Pos` — parent `Facial`; visible=False; members=6
- `Facial Tweaks` — parent `Facial`; visible=False; members=0
- `Eyetracker` — parent `Facial`; visible=False; members=2
- `Cartoon Mouth` — parent `Facial`; visible=False; members=6
- `Tongue` — parent `Facial`; visible=False; members=3
- `MainEyeControl` — parent `Facial`; visible=True; members=1
- `Emotions` — parent `Facial`; visible=True; members=0
- `MouthBonesTweaks` — parent `Facial Tweaks`; visible=True; members=14
- `Eye Tweaks` — parent `Facial Tweaks`; visible=True; members=16
- `FaceDriver` — parent `Head`; visible=True; members=0
- `Left Arm 4x4` — parent `Left Finger Tweaks`; visible=True; members=15
- `Left Arm 4x3` — parent `Left Finger Tweaks`; visible=False; members=15
- `Left Arm 3x3` — parent `Left Finger Tweaks`; visible=False; members=12
- `Right Arm 4x4` — parent `Right Finger Tweaks`; visible=True; members=15
- `Right Arm 4x3` — parent `Right Finger Tweaks`; visible=False; members=15
- `Right Arm 3x3` — parent `Right Finger Tweaks`; visible=False; members=12
- `Facial` — parent `FaceDriver`; visible=True; members=1
- `Custom Default Bones` — parent `Internal`; visible=False; members=0
- `Anger` — parent `Emotions`; visible=False; members=2
- `Eyeshape` — parent `Emotions`; visible=False; members=2
- `Blush` — parent `Emotions`; visible=False; members=1

## Bone inventory

| Bone | Parent | Collection(s) | Deform | Connected | Head | Tail | Roll (rad) | Length | Rotation mode | Constraints |
|---|---|---|---:|---:|---|---|---:|---:|---|---|
| Body Bendy Tail.001 | — | Internal | True | False | (-1, 0, 2.4) | (-1, 0, 3) | 0 | 0.6 | QUATERNION | COPY_LOCATION[Body Top Bend; inf=1] |
| Body Bendy Head.001 | — | Internal | True | False | (-1, 0, 0.6) | (-1, 0, 1.2) | 0 | 0.6 | QUATERNION | COPY_LOCATION[Body Bendy Head; inf=1] |
| body_bendy_scale_thing | Body Bendy Head.001 | Internal | True | False | (-1, 0, 1.2) | (-1, 0, 2.4) | 0 | 1.2 | QUATERNION | STRETCH_TO[Body Bendy Tail.001; inf=1] |
| Left Shoulder Internal | — | Internal | True | False | (0.2, 0, 2.2) | (0.4, 0, 2.2) | 0 | 0.2 | QUATERNION | COPY_TRANSFORMS[Left Shoulder; inf=1] |
| Right Shoulder Internal | — | Internal | True | False | (-0.2, 0, 2.2) | (-0.4, 0, 2.2) | 0 | 0.2 | QUATERNION | COPY_TRANSFORMS[Right Shoulder; inf=1] |
| Jaw Left Bendy Head | — | Internal | True | False | (0.6, -0.4, 2.4) | (0.4, -0.4, 2.4) | 0 | 0.2 | QUATERNION | CHILD_OF[Jaw; inf=1]<br>CHILD_OF[Head; inf=0] |
| Jaw Left Bendy | Jaw Left Bendy Head | Internal | True | False | (0.4, -0.4, 2.4) | (0, -0.4, 2.4) | 0 | 0.4 | QUATERNION | STRETCH_TO[Jaw Left Bendy Tail; inf=1] |
| Jaw Right Bendy Head | — | Internal | True | False | (-0.6, -0.4, 2.4) | (-0.4, -0.4, 2.4) | 2e-07 | 0.2 | QUATERNION | CHILD_OF[Jaw; inf=1]<br>CHILD_OF[Head; inf=0] |
| Jaw Right Bendy | Jaw Right Bendy Head | Internal | True | False | (-0.4, -0.4, 2.4) | (0, -0.4, 2.4) | 2e-07 | 0.4 | QUATERNION | STRETCH_TO[Jaw Right Bendy Tail; inf=1] |
| Left Leg Tweak 3 | — | Left Leg Tweak | True | False | (0.2, 0, 0.6) | (0.2, 0, 0.4) | -1.5708 | 0.2 | QUATERNION | TRANSFORM[Left Leg Lower Deform; inf=1]<br>TRANSFORM[Left Leg Lower Deform; inf=0]<br>TRANSFORM[Left Leg Lower Deform; inf=0]<br>ARMATURE[; inf=1] |
| Left Leg Tweak 4 | — | Left Leg Tweak | True | False | (0.2, 0, 0.4) | (0.2, 0, 0.2) | -1.5708 | 0.2 | QUATERNION | ARMATURE[; inf=1]<br>TRANSFORM[Left Leg Lower Deform; inf=0] |
| Left Leg IK Pole Line | Left Leg Tweak 4 | Left Leg IK | True | False | (0.2, 0, 0.4) | (0.2, -0.7, 0.4) | 3.14159 | 0.7 | QUATERNION | STRETCH_TO[Left Leg IK Pole; inf=1] |
| Left Leg Tweak 5 | — | Left Leg Tweak | True | False | (0.2, 0, 0.25) | (0.2, 0, 0.05) | -1.5708 | 0.2 | QUATERNION | ARMATURE[; inf=1] |
| Right Leg Tweak 3 | — | Right Leg Tweak | True | False | (-0.2, 0, 0.6) | (-0.2, 0, 0.4) | -1.5708 | 0.2 | QUATERNION | TRANSFORM[Right Leg Lower Deform; inf=1]<br>TRANSFORM[Right Leg Lower Deform; inf=0]<br>TRANSFORM[Right Leg Lower Deform; inf=0]<br>ARMATURE[; inf=1] |
| Right Leg Tweak 4 | — | Right Leg Tweak | True | False | (-0.2, 0, 0.4) | (-0.2, 0, 0.2) | -1.5708 | 0.2 | QUATERNION | ARMATURE[; inf=1]<br>TRANSFORM[Right Leg Lower Deform; inf=0] |
| Right Leg IK Pole Line | Right Leg Tweak 4 | Right Leg IK | True | False | (-0.2, 0, 0.4) | (-0.2, -0.7, 0.4) | -3.14159 | 0.7 | QUATERNION | STRETCH_TO[Right Leg IK Pole; inf=1] |
| Right Leg Tweak 5 | — | Right Leg Tweak | True | False | (-0.2, 0, 0.25) | (-0.2, 0, 0.05) | -1.5708 | 0.2 | QUATERNION | ARMATURE[; inf=1] |
| Left Arm Tweak 3 | — | Left Arm Tweak | True | False | (1, -1e-07, 2.2) | (1.2, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | TRANSFORM[Left Arm Lower Deform; inf=1]<br>TRANSFORM[Left Arm Lower Deform; inf=0]<br>TRANSFORM[Left Arm Lower Deform; inf=0]<br>ARMATURE[; inf=1] |
| Left Arm Tweak 4 | — | Left Arm Tweak | True | False | (1.2, -1e-07, 2.2) | (1.4, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | ARMATURE[; inf=1]<br>TRANSFORM[Left Arm Lower Deform; inf=0] |
| Left Arm Tweak 5 | — | Left Arm Tweak | True | False | (1.35, -1e-07, 2.2) | (1.55, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | ARMATURE[; inf=1] |
| Right Arm Tweak 3 | — | Right Arm Tweak | True | False | (-1, -1e-07, 2.2) | (-1.2, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | TRANSFORM[Right Arm Lower Deform; inf=1]<br>TRANSFORM[Right Arm Lower Deform; inf=0]<br>TRANSFORM[Right Arm Lower Deform; inf=0]<br>ARMATURE[; inf=1] |
| Right Arm Tweak 4 | — | Right Arm Tweak | True | False | (-1.2, -1e-07, 2.2) | (-1.4, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | ARMATURE[; inf=1]<br>TRANSFORM[Right Arm Lower Deform; inf=0] |
| Right Arm Tweak 5 | — | Right Arm Tweak | True | False | (-1.35, -1e-07, 2.2) | (-1.55, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | ARMATURE[; inf=1] |
| Left Arm Scale | — | Internal | True | False | (1, -1e-07, 2.2) | (1.3, -1e-07, 2.2) | 0 | 0.3 | QUATERNION | COPY_SCALE[Left Arm Scale Internal; inf=1] |
| Right Arm Scale | — | Internal | True | False | (-1, -1e-07, 2.2) | (-1.3, -1e-07, 2.2) | 0 | 0.3 | QUATERNION | COPY_SCALE[Right Arm Scale Internal; inf=1] |
| Left Leg Scale | — | Internal | True | False | (0.2, -0.001014, 0.6) | (0.2, -0.001014, 0.3) | -0 | 0.3 | QUATERNION | TRANSFORM[Root; inf=0] |
| Right Leg Scale | — | Internal | True | False | (-0.2, -0.001014, 0.6) | (-0.2, -0.001014, 0.3) | 0 | 0.3 | QUATERNION | TRANSFORM[Root; inf=0] |
| Deform Bone Display | — | Internal | True | False | (0, 0, 0) | (0, 1, 1e-07) | 0 | 1 | QUATERNION | — |
| root_scale | — | Internal | True | False | (0, 0, 0) | (0, 0, 1) | 0 | 1 | QUATERNION | TRANSFORM[Deform Bone Display; inf=1] |
| Root | root_scale | Ice Cube | True | False | (0, 0, 0) | (0, 0, 1) | 0 | 1 | QUATERNION | — |
| Waist | Root | Body | True | False | (0, 0, 1.2) | (2e-07, 0, 1.746) | 0 | 0.546 | QUATERNION | — |
| Body | Waist | Body Tweak | True | False | (0, 0, 1.75) | (2e-07, 0, 2.296) | -0 | 0.546 | QUATERNION | — |
| Body Top Bend | Body | Body | True | False | (0, 0, 2) | (0, 0, 2.42) | 0 | 0.42 | QUATERNION | TRANSFORM[Hip; inf=1]<br>COPY_LOCATION[Hip; inf=0.333333] |
| Body Bendy Tail | Body Top Bend | Body Tweak | True | False | (0, 0, 2.4) | (0, 0, 3) | -0 | 0.6 | QUATERNION | — |
| Left Shoulder | Body Bendy Tail | Shoulders | True | False | (0.2, 0, 2.2) | (0.4, 0, 2.2) | -0 | 0.2 | QUATERNION | — |
| Left Arm POS Correction | Left Shoulder | Internal | True | False | (0.6, 0, 2.2) | (0.6, 0, 2.4) | -0 | 0.2 | QUATERNION | TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0] |
| Left Arm Upper FK | Left Arm POS Correction | Left Arm FK | True | False | (0.6, 0, 2.2) | (1, -1e-07, 2.2) | -1e-07 | 0.4 | QUATERNION | — |
| Left Arm Lower FK | Left Arm Upper FK | Left Arm FK | True | True | (1, -1e-07, 2.2) | (1.4, -1e-07, 2.2) | 0 | 0.4 | QUATERNION | LIMIT_ROTATION[; inf=1] |
| Left Arm IK Pole Target | Left Arm Lower FK | Internal | True | False | (1, 0.8, 2.2) | (1, 1, 2.2) | 0 | 0.2 | QUATERNION | — |
| Left Arm Upper IK Parent | Left Arm POS Correction | Left Arm IK | True | False | (0.6, 0, 2.2) | (1, -1e-07, 2.2) | -1e-07 | 0.4 | QUATERNION | — |
| Left Arm Stretch | Left Arm Upper IK Parent | Internal | True | False | (0.6, 0, 2.2) | (1.4, -1e-07, 2.2) | -1e-07 | 0.8 | QUATERNION | STRETCH_TO[Left Arm IK Inner; inf=0]<br>LIMIT_SCALE[; inf=1] |
| Left Arm Upper IK | Left Arm Stretch | Internal | True | False | (0.6, 0, 2.2) | (1, -1e-07, 2.2) | -1e-07 | 0.4 | QUATERNION | IK[Left Arm IK Pole; inf=1] |
| Left Arm Lower IK | Left Arm Upper IK | Internal | True | True | (1, -1e-07, 2.2) | (1.4, -1e-07, 2.2) | 0 | 0.4 | QUATERNION | IK[Left Arm IK Inner; inf=1] |
| Left Arm Upper Deform | Left Arm POS Correction | Internal | True | False | (0.6, 0, 2.2) | (1, -1e-07, 2.2) | -1e-07 | 0.4 | QUATERNION | COPY_TRANSFORMS[Left Arm Upper FK; inf=1]<br>COPY_TRANSFORMS[Left Arm Upper IK; inf=0] |
| Left Arm Spline | Left Arm Upper Deform | Internal | True | False | (0.4, 0, 2.2) | (0.5, 0, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 1; inf=1] |
| Left Arm Spline.001 | Left Arm Spline | Internal | True | True | (0.5, 0, 2.2) | (0.6, 0, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 2; inf=1]<br>COPY_ROTATION[Left Arm Tweak 1; inf=0.666667] |
| Left Arm Spline.002 | Left Arm Spline.001 | Internal | True | True | (0.6, 0, 2.2) | (0.7, -0, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 2; inf=1]<br>COPY_ROTATION[Left Arm Tweak 1; inf=0.333333] |
| Left Arm Spline.003 | Left Arm Spline.002 | Internal | True | True | (0.7, -0, 2.2) | (0.8, -0, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 2; inf=1] |
| Left Arm Spline.004 | Left Arm Spline.003 | Internal | True | True | (0.8, -0, 2.2) | (0.9, -0, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 3; inf=1]<br>COPY_ROTATION[Left Arm Tweak 2; inf=0.666667] |
| Left Arm Spline.005 | Left Arm Spline.004 | Internal | True | True | (0.9, -0, 2.2) | (1, -1e-07, 2.2) | -6e-07 | 0.1 | QUATERNION | SPLINE_IK[Left Arm Spline Upper; inf=1]<br>COPY_ROTATION[Left Arm Tweak 3; inf=1]<br>COPY_ROTATION[Left Arm Tweak 2; inf=0.333333] |
| Left Arm Spline.006 | Left Arm Spline.005 | Internal | True | True | (1, -1e-07, 2.2) | (1.1, -1e-07, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 4; inf=1]<br>COPY_ROTATION[Left Arm Tweak 3; inf=0.666667] |
| Left Arm Spline.007 | Left Arm Spline.006 | Internal | True | True | (1.1, -1e-07, 2.2) | (1.2, -1e-07, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 4; inf=1]<br>COPY_ROTATION[Left Arm Tweak 3; inf=0.333333] |
| Left Arm Spline.008 | Left Arm Spline.007 | Internal | True | True | (1.2, -1e-07, 2.2) | (1.3, -1e-07, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 4; inf=1] |
| Left Arm Spline.009 | Left Arm Spline.008 | Internal | True | True | (1.3, -1e-07, 2.2) | (1.4, -1e-07, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 6; inf=1]<br>COPY_ROTATION[Left Arm Tweak 4; inf=0.666667] |
| Left Arm Spline.010 | Left Arm Spline.009 | Internal | True | True | (1.4, -1e-07, 2.2) | (1.5, -1e-07, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Left Arm Tweak 6; inf=1]<br>COPY_ROTATION[Left Arm Tweak 4; inf=0.333333] |
| Left Arm Spline.011 | Left Arm Spline.010 | Internal | True | True | (1.5, -1e-07, 2.2) | (1.6, -1e-07, 2.2) | 6e-07 | 0.1 | QUATERNION | SPLINE_IK[Left Arm Spline Lower; inf=1]<br>COPY_ROTATION[Left Arm Tweak 6; inf=1] |
| Left Arm Tweak 1 | Left Arm Upper Deform | Left Arm Tweak | True | False | (0.4, 0, 2.2) | (0.6, -0, 2.2) | 0 | 0.2 | QUATERNION | — |
| Left Arm Tweak 2 | Left Arm Upper Deform | Left Arm Tweak | True | False | (0.7, -0, 2.2) | (0.9, -1e-07, 2.2) | -3e-07 | 0.2 | QUATERNION | — |
| Left Arm Lower Deform | Left Arm Upper Deform | Internal | True | True | (1, -1e-07, 2.2) | (1.4, -1e-07, 2.2) | 0 | 0.4 | QUATERNION | COPY_TRANSFORMS[Left Arm Lower FK; inf=1]<br>COPY_TRANSFORMS[Left Arm Lower IK; inf=0] |
| Left Hand Rotation REAL | Left Arm Lower Deform | Internal | True | False | (1.35, -0.26, 2.2) | (1.55, -0.26, 2.2) | 0 | 0.2 | QUATERNION | TRANSFORM[Left Hand Rotation; inf=1]<br>LIMIT_LOCATION[; inf=1] |
| Left Arm Bendy Tail | Left Arm Lower Deform | Internal | True | False | (1.4, -1e-07, 2.2) | (1.46, -1e-07, 2.2) | 0 | 0.06 | QUATERNION | — |
| Left Arm Wrist Control | Left Arm Lower Deform | Left Arm | True | False | (1.4, -1e-07, 2.2) | (1.6, -2e-07, 2.2) | 9e-07 | 0.2 | QUATERNION | COPY_ROTATION[Left Arm IK Inner; inf=0]<br>COPY_SCALE[Left Arm IK Inner; inf=0] |
| Left Arm Scale Internal | Left Arm Wrist Control | Internal | True | False | (2.5, 0, 2.2) | (2.8, 0, 2.2) | -0 | 0.3 | QUATERNION | TRANSFORM[Root; inf=0] |
| Left Arm Tweak 6 | Left Arm Wrist Control | Left Arm Tweak | True | False | (1.6, -1e-07, 2.2) | (1.8, -2e-07, 2.2) | 9e-07 | 0.2 | QUATERNION | — |
| Left Finger Rotation | Left Arm Tweak 6 | Internal | True | False | (1.5, 0, 2.2) | (1.7, 0, 2.2) | 0 | 0.2 | QUATERNION | TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>COPY_SCALE[Left Arm Scale Internal; inf=1] |
| Left Finger Thing | Left Finger Rotation | Internal | True | False | (1.5, 0, 2.2) | (1.6, 0, 2.2) | 0 | 0.0999999 | QUATERNION | — |
| Left Index 1 | Left Finger Thing | Left Arm 4x4 | True | False | (1.45, -0.15, 2.35) | (1.55, -0.15, 2.35) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 2 | Left Index 1 | Left Arm 4x4 | True | True | (1.55, -0.15, 2.35) | (1.65, -0.15, 2.35) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 3 | Left Index 2 | Left Arm 4x4 | True | True | (1.65, -0.15, 2.35) | (1.8, -0.15, 2.35) | 0 | 0.15 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Middle 1 | Left Finger Thing | Left Arm 4x4 | True | False | (1.45, -0.05, 2.35) | (1.55, -0.05, 2.35) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 2 | Left Middle 1 | Left Arm 4x4 | True | True | (1.55, -0.05, 2.35) | (1.65, -0.05, 2.35) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 3 | Left Middle 2 | Left Arm 4x4 | True | True | (1.65, -0.05, 2.35) | (1.8, -0.05, 2.35) | 0 | 0.15 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Ring 1 | Left Finger Thing | Left Arm 4x4 | True | False | (1.45, 0.05, 2.35) | (1.55, 0.05, 2.35) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Ring 2 | Left Ring 1 | Left Arm 4x4 | True | True | (1.55, 0.05, 2.35) | (1.65, 0.05, 2.35) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Ring 3 | Left Ring 2 | Left Arm 4x4 | True | True | (1.65, 0.05, 2.35) | (1.8, 0.05, 2.35) | 0 | 0.15 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Pinky 1 | Left Finger Thing | Left Arm 4x4 | True | False | (1.45, 0.15, 2.35) | (1.55, 0.15, 2.35) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 2 | Left Pinky 1 | Left Arm 4x4 | True | True | (1.55, 0.15, 2.35) | (1.65, 0.15, 2.35) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 3 | Left Pinky 2 | Left Arm 4x4 | True | True | (1.65, 0.15, 2.35) | (1.8, 0.15, 2.35) | 0 | 0.15 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Thumb 1 | Left Finger Thing | Left Arm 4x4 | True | False | (1.45, -0.15, 2.05) | (1.55, -0.15, 2.05) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 2 | Left Thumb 1 | Left Arm 4x4 | True | True | (1.55, -0.15, 2.05) | (1.6, -0.15, 2.05) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 3 | Left Thumb 2 | Left Arm 4x4 | True | True | (1.6, -0.15, 2.05) | (1.7, -0.15, 2.05) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Finger Ring | Left Finger Thing | Left Arm Fingers | True | False | (1.5, 0.05, 2.45) | (1.6, 0.05, 2.45) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1] |
| Left Finger Thumb | Left Finger Thing | Left Arm Fingers | True | False | (1.5, -0.25, 2.05) | (1.6, -0.25, 2.05) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1] |
| Left Index 1 4x3 | Left Finger Thing | Left Arm 4x3 | True | False | (1.45, -0.15, 2.3) | (1.55, -0.15, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 2 4x3 | Left Index 1 4x3 | Left Arm 4x3 | True | True | (1.55, -0.15, 2.3) | (1.65, -0.15, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 3 4x3 | Left Index 2 4x3 | Left Arm 4x3 | True | True | (1.65, -0.15, 2.3) | (1.7, -0.15, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Middle 1 4x3 | Left Finger Thing | Left Arm 4x3 | True | False | (1.45, -0.05, 2.3) | (1.55, -0.05, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 2 4x3 | Left Middle 1 4x3 | Left Arm 4x3 | True | True | (1.55, -0.05, 2.3) | (1.65, -0.05, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 3 4x3 | Left Middle 2 4x3 | Left Arm 4x3 | True | True | (1.65, -0.05, 2.3) | (1.7, -0.05, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Ring 1 4x3 | Left Finger Thing | Left Arm 4x3 | True | False | (1.45, 0.05, 2.3) | (1.55, 0.05, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Ring 2 4x3 | Left Ring 1 4x3 | Left Arm 4x3 | True | True | (1.55, 0.05, 2.3) | (1.65, 0.05, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Ring 3 4x3 | Left Ring 2 4x3 | Left Arm 4x3 | True | True | (1.65, 0.05, 2.3) | (1.7, 0.05, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Ring; inf=1] |
| Left Pinky 1 4x3 | Left Finger Thing | Left Arm 4x3 | True | False | (1.45, 0.15, 2.3) | (1.55, 0.15, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 2 4x3 | Left Pinky 1 4x3 | Left Arm 4x3 | True | True | (1.55, 0.15, 2.3) | (1.65, 0.15, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 3 4x3 | Left Pinky 2 4x3 | Left Arm 4x3 | True | True | (1.65, 0.15, 2.3) | (1.7, 0.15, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Thumb 1 4x3 | Left Finger Thing | Left Arm 4x3 | True | False | (1.45, -0.15, 2.1) | (1.55, -0.15, 2.1) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 2 4x3 | Left Thumb 1 4x3 | Left Arm 4x3 | True | True | (1.55, -0.15, 2.1) | (1.6, -0.15, 2.1) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 3 4x3 | Left Thumb 2 4x3 | Left Arm 4x3 | True | True | (1.6, -0.15, 2.1) | (1.7, -0.15, 2.1) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Index 1 3x3 | Left Finger Thing | Left Arm 3x3 | True | False | (1.45, -0.1, 2.3) | (1.55, -0.1, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 2 3x3 | Left Index 1 3x3 | Left Arm 3x3 | True | True | (1.55, -0.1, 2.3) | (1.65, -0.1, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Index 3 3x3 | Left Index 2 3x3 | Left Arm 3x3 | True | True | (1.65, -0.1, 2.3) | (1.7, -0.1, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Index; inf=1] |
| Left Middle 1 3x3 | Left Finger Thing | Left Arm 3x3 | True | False | (1.45, -0, 2.3) | (1.55, -0, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 2 3x3 | Left Middle 1 3x3 | Left Arm 3x3 | True | True | (1.55, -0, 2.3) | (1.65, -0, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Middle 3 3x3 | Left Middle 2 3x3 | Left Arm 3x3 | True | True | (1.65, -0, 2.3) | (1.7, -0, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Middle; inf=1] |
| Left Pinky 1 3x3 | Left Finger Thing | Left Arm 3x3 | True | False | (1.45, 0.1, 2.3) | (1.55, 0.1, 2.3) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 2 3x3 | Left Pinky 1 3x3 | Left Arm 3x3 | True | True | (1.55, 0.1, 2.3) | (1.65, 0.1, 2.3) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Pinky 3 3x3 | Left Pinky 2 3x3 | Left Arm 3x3 | True | True | (1.65, 0.1, 2.3) | (1.7, 0.1, 2.3) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Pinky; inf=1] |
| Left Thumb 1 3x3 | Left Finger Thing | Left Arm 3x3 | True | False | (1.45, -0.1, 2.1) | (1.55, -0.1, 2.1) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 2 3x3 | Left Thumb 1 3x3 | Left Arm 3x3 | True | True | (1.55, -0.1, 2.1) | (1.6, -0.1, 2.1) | 0 | 0.05 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Thumb 3 3x3 | Left Thumb 2 3x3 | Left Arm 3x3 | True | True | (1.6, -0.1, 2.1) | (1.7, -0.1, 2.1) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Left Finger Thumb; inf=1] |
| Left Finger Index Parent | Left Finger Thing | Internal | True | False | (1.5, -0.15, 2.45) | (1.5, -0.15, 2.55) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Left Finger Index | Left Finger Index Parent | Left Arm Fingers | True | False | (1.5, -0.15, 2.45) | (1.6, -0.15, 2.45) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1] |
| Left Finger Middle Parent | Left Finger Thing | Internal | True | False | (1.5, -0.05, 2.45) | (1.5, -0.05, 2.55) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Left Finger Middle | Left Finger Middle Parent | Left Arm Fingers | True | False | (1.5, -0.05, 2.45) | (1.6, -0.05, 2.45) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1] |
| Left Finger Pinky Parent | Left Finger Thing | Internal | True | False | (1.5, 0.15, 2.45) | (1.5, 0.15, 2.55) | 0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Left Finger Pinky | Left Finger Pinky Parent | Left Arm Fingers | True | False | (1.5, 0.15, 2.45) | (1.6, 0.15, 2.45) | 0 | 0.0999997 | QUATERNION | TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1]<br>TRANSFORM[Left Fingers Main; inf=1] |
| Left Fingers Main | Left Finger Rotation | Left Arm Fingers | True | False | (1.3, 0, 2.45) | (1.6, 0, 2.45) | 0 | 0.3 | QUATERNION | — |
| Left Arm Twist | Left Arm Wrist Control | Left Arm | True | False | (1.6, 0, 2.2) | (1.9, 0, 2.2) | -0 | 0.3 | QUATERNION | — |
| Left Arm IK Target | Left Arm Wrist Control | Internal | True | False | (1.6, 0, 2.2) | (1.9, 0, 2.2) | -0 | 0.3 | QUATERNION | — |
| Left Hand Rotation | Left Arm Lower Deform | Left Arm Fingers | True | False | (1.35, -1e-07, 2.2) | (1.55, -1e-07, 2.2) | 0 | 0.2 | QUATERNION | — |
| Left Finger ROT Internal | Left Arm Lower Deform | Internal | True | False | (1.5, 0, 2.2) | (1.7, 0, 2.2) | 0 | 0.2 | QUATERNION | COPY_ROTATION[Left Finger Rotation; inf=1] |
| Left Arm Bendy Head | Left Arm Upper Deform | Internal | True | False | (0.4, 0, 2.2) | (0.5, 0, 2.2) | 0 | 0.1 | QUATERNION | — |
| Left Arm BB | Left Arm Bendy Head | Internal | True | False | (0.4, 0, 2.2) | (1.4, -1e-07, 2.2) | -1e-07 | 1 | QUATERNION | STRETCH_TO[Left Arm Bendy Tail; inf=1] |
| Left Arm IK Pole Line | Left Arm Upper Deform | Left Arm IK | True | False | (1, -1e-07, 2.2) | (1, 0.8, 2.2) | 0 | 0.8 | QUATERNION | STRETCH_TO[Left Arm IK Pole; inf=1] |
| Right Shoulder | Body Bendy Tail | Shoulders | True | False | (-0.2, 0, 2.2) | (-0.4, 0, 2.2) | 0 | 0.2 | QUATERNION | — |
| Right Arm POS Correction | Right Shoulder | Internal | True | False | (-0.6, 0, 2.2) | (-0.6, 0, 2.4) | 0 | 0.2 | QUATERNION | TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0] |
| Right Arm Upper FK | Right Arm POS Correction | Right Arm FK | True | False | (-0.6, 0, 2.2) | (-1, -1e-07, 2.2) | 1e-07 | 0.4 | QUATERNION | — |
| Right Arm Lower FK | Right Arm Upper FK | Right Arm FK | True | True | (-1, -1e-07, 2.2) | (-1.4, -1e-07, 2.2) | -0 | 0.4 | QUATERNION | LIMIT_ROTATION[; inf=1] |
| Right Arm IK Pole Target | Right Arm Lower FK | Internal | True | False | (-1, 0.8, 2.2) | (-1, 1, 2.2) | -0 | 0.2 | QUATERNION | — |
| Right Arm Upper IK Parent | Right Arm POS Correction | Right Arm IK | True | False | (-0.6, 0, 2.2) | (-1, -1e-07, 2.2) | 1e-07 | 0.4 | QUATERNION | — |
| Right Arm Stretch | Right Arm Upper IK Parent | Internal | True | False | (-0.6, 0, 2.2) | (-1.4, -1e-07, 2.2) | 1e-07 | 0.8 | QUATERNION | STRETCH_TO[Right Arm IK Inner; inf=0]<br>LIMIT_SCALE[; inf=1] |
| Right Arm Upper IK | Right Arm Stretch | Internal | True | False | (-0.6, 0, 2.2) | (-1, -1e-07, 2.2) | 1e-07 | 0.4 | QUATERNION | IK[Right Arm IK Pole; inf=1] |
| Right Arm Lower IK | Right Arm Upper IK | Internal | True | True | (-1, -1e-07, 2.2) | (-1.4, -1e-07, 2.2) | -0 | 0.4 | QUATERNION | IK[Right Arm IK Inner; inf=1] |
| Right Arm Upper Deform | Right Arm POS Correction | Internal | True | False | (-0.6, 0, 2.2) | (-1, -1e-07, 2.2) | 1e-07 | 0.4 | QUATERNION | COPY_TRANSFORMS[Right Arm Upper FK; inf=1]<br>COPY_TRANSFORMS[Right Arm Upper IK; inf=0] |
| Right Arm Spline | Right Arm Upper Deform | Internal | True | False | (-0.4, 0, 2.2) | (-0.5, 0, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 1; inf=1] |
| Right Arm Spline.001 | Right Arm Spline | Internal | True | True | (-0.5, 0, 2.2) | (-0.6, 0, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 2; inf=1]<br>COPY_ROTATION[Right Arm Tweak 1; inf=0.666667] |
| Right Arm Spline.002 | Right Arm Spline.001 | Internal | True | True | (-0.6, 0, 2.2) | (-0.7, -0, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 2; inf=1]<br>COPY_ROTATION[Right Arm Tweak 1; inf=0.333333] |
| Right Arm Spline.003 | Right Arm Spline.002 | Internal | True | True | (-0.7, -0, 2.2) | (-0.8, -0, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 2; inf=1] |
| Right Arm Spline.004 | Right Arm Spline.003 | Internal | True | True | (-0.8, -0, 2.2) | (-0.9, -0, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 3; inf=1]<br>COPY_ROTATION[Right Arm Tweak 2; inf=0.666667] |
| Right Arm Spline.005 | Right Arm Spline.004 | Internal | True | True | (-0.9, -0, 2.2) | (-1, -1e-07, 2.2) | 6e-07 | 0.1 | QUATERNION | SPLINE_IK[Right Arm Spline Upper; inf=1]<br>COPY_ROTATION[Right Arm Tweak 3; inf=1]<br>COPY_ROTATION[Right Arm Tweak 2; inf=0.333333] |
| Right Arm Spline.006 | Right Arm Spline.005 | Internal | True | True | (-1, -1e-07, 2.2) | (-1.1, -1e-07, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 4; inf=1]<br>COPY_ROTATION[Right Arm Tweak 3; inf=0.666667] |
| Right Arm Spline.007 | Right Arm Spline.006 | Internal | True | True | (-1.1, -1e-07, 2.2) | (-1.2, -1e-07, 2.2) | 0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 4; inf=1]<br>COPY_ROTATION[Right Arm Tweak 3; inf=0.333333] |
| Right Arm Spline.008 | Right Arm Spline.007 | Internal | True | True | (-1.2, -1e-07, 2.2) | (-1.3, -1e-07, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 4; inf=1] |
| Right Arm Spline.009 | Right Arm Spline.008 | Internal | True | True | (-1.3, -1e-07, 2.2) | (-1.4, -1e-07, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 6; inf=1]<br>COPY_ROTATION[Right Arm Tweak 4; inf=0.666667] |
| Right Arm Spline.010 | Right Arm Spline.009 | Internal | True | True | (-1.4, -1e-07, 2.2) | (-1.5, -1e-07, 2.2) | -0 | 0.1 | QUATERNION | COPY_ROTATION[Right Arm Tweak 6; inf=1]<br>COPY_ROTATION[Right Arm Tweak 4; inf=0.333333] |
| Right Arm Spline.011 | Right Arm Spline.010 | Internal | True | True | (-1.5, -1e-07, 2.2) | (-1.6, -1e-07, 2.2) | -6e-07 | 0.1 | QUATERNION | SPLINE_IK[Right Arm Spline Lower; inf=1]<br>COPY_ROTATION[Right Arm Tweak 6; inf=1] |
| Right Arm Tweak 1 | Right Arm Upper Deform | Right Arm Tweak | True | False | (-0.4, 0, 2.2) | (-0.6, -0, 2.2) | -0 | 0.2 | QUATERNION | — |
| Right Arm Tweak 2 | Right Arm Upper Deform | Right Arm Tweak | True | False | (-0.7, -0, 2.2) | (-0.9, -1e-07, 2.2) | 3e-07 | 0.2 | QUATERNION | — |
| Right Arm Lower Deform | Right Arm Upper Deform | Internal | True | True | (-1, -1e-07, 2.2) | (-1.4, -1e-07, 2.2) | -0 | 0.4 | QUATERNION | COPY_TRANSFORMS[Right Arm Lower FK; inf=1]<br>COPY_TRANSFORMS[Right Arm Lower IK; inf=0] |
| Right Hand Rotation Internal | Right Arm Lower Deform | Internal | True | False | (-1.35, -0.26, 2.2) | (-1.55, -0.26, 2.2) | -0 | 0.2 | QUATERNION | TRANSFORM[Right Hand Rotation; inf=1]<br>LIMIT_LOCATION[; inf=1] |
| Right Arm Bendy Tail | Right Arm Lower Deform | Internal | True | False | (-1.4, -1e-07, 2.2) | (-1.46, -1e-07, 2.2) | -0 | 0.06 | QUATERNION | — |
| Right Arm Wrist Control | Right Arm Lower Deform | Right Arm | True | False | (-1.4, -1e-07, 2.2) | (-1.6, -2e-07, 2.2) | -9e-07 | 0.2 | QUATERNION | COPY_ROTATION[Right Arm IK Inner; inf=0]<br>COPY_SCALE[Right Arm IK Inner; inf=0] |
| Right Arm Scale Internal | Right Arm Wrist Control | Internal | True | False | (-2.5, 0, 2.2) | (-2.8, 0, 2.2) | 0 | 0.3 | QUATERNION | TRANSFORM[Root; inf=0] |
| Right Arm Tweak 6 | Right Arm Wrist Control | Right Arm Tweak | True | False | (-1.6, -1e-07, 2.2) | (-1.8, -2e-07, 2.2) | -9e-07 | 0.2 | QUATERNION | — |
| Right Finger Rotation | Right Arm Tweak 6 | Internal | True | False | (-1.5, 0, 2.2) | (-1.7, 0, 2.2) | -0 | 0.2 | QUATERNION | TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>TRANSFORM[Root; inf=0]<br>COPY_SCALE[Right Arm Scale Internal; inf=1] |
| Right Finger Thing | Right Finger Rotation | Internal | True | False | (-1.5, 0, 2.2) | (-1.6, 0, 2.2) | -0 | 0.0999999 | QUATERNION | — |
| Right Index 1 | Right Finger Thing | Right Arm 4x4 | True | False | (-1.45, -0.15, 2.35) | (-1.55, -0.15, 2.35) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 2 | Right Index 1 | Right Arm 4x4 | True | True | (-1.55, -0.15, 2.35) | (-1.65, -0.15, 2.35) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 3 | Right Index 2 | Right Arm 4x4 | True | True | (-1.65, -0.15, 2.35) | (-1.8, -0.15, 2.35) | -0 | 0.15 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Middle 1 | Right Finger Thing | Right Arm 4x4 | True | False | (-1.45, -0.05, 2.35) | (-1.55, -0.05, 2.35) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 2 | Right Middle 1 | Right Arm 4x4 | True | True | (-1.55, -0.05, 2.35) | (-1.65, -0.05, 2.35) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 3 | Right Middle 2 | Right Arm 4x4 | True | True | (-1.65, -0.05, 2.35) | (-1.8, -0.05, 2.35) | -0 | 0.15 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Ring 1 | Right Finger Thing | Right Arm 4x4 | True | False | (-1.45, 0.05, 2.35) | (-1.55, 0.05, 2.35) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Ring 2 | Right Ring 1 | Right Arm 4x4 | True | True | (-1.55, 0.05, 2.35) | (-1.65, 0.05, 2.35) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Ring 3 | Right Ring 2 | Right Arm 4x4 | True | True | (-1.65, 0.05, 2.35) | (-1.8, 0.05, 2.35) | -0 | 0.15 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Pinky 1 | Right Finger Thing | Right Arm 4x4 | True | False | (-1.45, 0.15, 2.35) | (-1.55, 0.15, 2.35) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 2 | Right Pinky 1 | Right Arm 4x4 | True | True | (-1.55, 0.15, 2.35) | (-1.65, 0.15, 2.35) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 3 | Right Pinky 2 | Right Arm 4x4 | True | True | (-1.65, 0.15, 2.35) | (-1.8, 0.15, 2.35) | -0 | 0.15 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Thumb 1 | Right Finger Thing | Right Arm 4x4 | True | False | (-1.45, -0.15, 2.05) | (-1.55, -0.15, 2.05) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 2 | Right Thumb 1 | Right Arm 4x4 | True | True | (-1.55, -0.15, 2.05) | (-1.6, -0.15, 2.05) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 3 | Right Thumb 2 | Right Arm 4x4 | True | True | (-1.6, -0.15, 2.05) | (-1.7, -0.15, 2.05) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Finger Ring | Right Finger Thing | Right Arm Fingers | True | False | (-1.5, 0.05, 2.45) | (-1.6, 0.05, 2.45) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1] |
| Right Finger Thumb | Right Finger Thing | Right Arm Fingers | True | False | (-1.45, -0.25, 2.05) | (-1.55, -0.25, 2.05) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1] |
| Right Index 1 4x3 | Right Finger Thing | Right Arm 4x3 | True | False | (-1.45, -0.15, 2.3) | (-1.55, -0.15, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 2 4x3 | Right Index 1 4x3 | Right Arm 4x3 | True | True | (-1.55, -0.15, 2.3) | (-1.65, -0.15, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 3 4x3 | Right Index 2 4x3 | Right Arm 4x3 | True | True | (-1.65, -0.15, 2.3) | (-1.7, -0.15, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Middle 1 4x3 | Right Finger Thing | Right Arm 4x3 | True | False | (-1.45, -0.05, 2.3) | (-1.55, -0.05, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 2 4x3 | Right Middle 1 4x3 | Right Arm 4x3 | True | True | (-1.55, -0.05, 2.3) | (-1.65, -0.05, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 3 4x3 | Right Middle 2 4x3 | Right Arm 4x3 | True | True | (-1.65, -0.05, 2.3) | (-1.7, -0.05, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Ring 1 4x3 | Right Finger Thing | Right Arm 4x3 | True | False | (-1.45, 0.05, 2.3) | (-1.55, 0.05, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Ring 2 4x3 | Right Ring 1 4x3 | Right Arm 4x3 | True | True | (-1.55, 0.05, 2.3) | (-1.65, 0.05, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Ring 3 4x3 | Right Ring 2 4x3 | Right Arm 4x3 | True | True | (-1.65, 0.05, 2.3) | (-1.7, 0.05, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Ring; inf=1] |
| Right Pinky 1 4x3 | Right Finger Thing | Right Arm 4x3 | True | False | (-1.45, 0.15, 2.3) | (-1.55, 0.15, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 2 4x3 | Right Pinky 1 4x3 | Right Arm 4x3 | True | True | (-1.55, 0.15, 2.3) | (-1.65, 0.15, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 3 4x3 | Right Pinky 2 4x3 | Right Arm 4x3 | True | True | (-1.65, 0.15, 2.3) | (-1.7, 0.15, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Thumb 1 4x3 | Right Finger Thing | Right Arm 4x3 | True | False | (-1.45, -0.15, 2.1) | (-1.55, -0.15, 2.1) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 2 4x3 | Right Thumb 1 4x3 | Right Arm 4x3 | True | True | (-1.55, -0.15, 2.1) | (-1.6, -0.15, 2.1) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 3 4x3 | Right Thumb 2 4x3 | Right Arm 4x3 | True | True | (-1.6, -0.15, 2.1) | (-1.7, -0.15, 2.1) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Index 1 3x3 | Right Finger Thing | Right Arm 3x3 | True | False | (-1.45, -0.1, 2.3) | (-1.55, -0.1, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 2 3x3 | Right Index 1 3x3 | Right Arm 3x3 | True | True | (-1.55, -0.1, 2.3) | (-1.65, -0.1, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Index 3 3x3 | Right Index 2 3x3 | Right Arm 3x3 | True | True | (-1.65, -0.1, 2.3) | (-1.7, -0.1, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Index; inf=1] |
| Right Middle 1 3x3 | Right Finger Thing | Right Arm 3x3 | True | False | (-1.45, -0, 2.3) | (-1.55, -0, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 2 3x3 | Right Middle 1 3x3 | Right Arm 3x3 | True | True | (-1.55, -0, 2.3) | (-1.65, -0, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Middle 3 3x3 | Right Middle 2 3x3 | Right Arm 3x3 | True | True | (-1.65, -0, 2.3) | (-1.7, -0, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Middle; inf=1] |
| Right Pinky 1 3x3 | Right Finger Thing | Right Arm 3x3 | True | False | (-1.45, 0.1, 2.3) | (-1.55, 0.1, 2.3) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 2 3x3 | Right Pinky 1 3x3 | Right Arm 3x3 | True | True | (-1.55, 0.1, 2.3) | (-1.65, 0.1, 2.3) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Pinky 3 3x3 | Right Pinky 2 3x3 | Right Arm 3x3 | True | True | (-1.65, 0.1, 2.3) | (-1.7, 0.1, 2.3) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Pinky; inf=1] |
| Right Thumb 1 3x3 | Right Finger Thing | Right Arm 3x3 | True | False | (-1.45, -0.1, 2.1) | (-1.55, -0.1, 2.1) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 2 3x3 | Right Thumb 1 3x3 | Right Arm 3x3 | True | True | (-1.55, -0.1, 2.1) | (-1.6, -0.1, 2.1) | -0 | 0.05 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Thumb 3 3x3 | Right Thumb 2 3x3 | Right Arm 3x3 | True | True | (-1.6, -0.1, 2.1) | (-1.7, -0.1, 2.1) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Finger Thumb; inf=1] |
| Right Finger Index Parent | Right Finger Thing | Internal | True | False | (-1.5, -0.15, 2.45) | (-1.5, -0.15, 2.55) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Right Finger Index | Right Finger Index Parent | Right Arm Fingers | True | False | (-1.5, -0.15, 2.45) | (-1.6, -0.15, 2.45) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1] |
| Right Finger Middle Parent | Right Finger Thing | Internal | True | False | (-1.5, -0.05, 2.45) | (-1.5, -0.05, 2.55) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Right Finger Middle | Right Finger Middle Parent | Right Arm Fingers | True | False | (-1.5, -0.05, 2.45) | (-1.6, -0.05, 2.45) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1] |
| Right Finger Pinky Parent | Right Finger Thing | Internal | True | False | (-1.5, 0.15, 2.45) | (-1.5, 0.15, 2.55) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0] |
| Right Finger Pinky | Right Finger Pinky Parent | Right Arm Fingers | True | False | (-1.5, 0.15, 2.45) | (-1.6, 0.15, 2.45) | -0 | 0.0999997 | QUATERNION | TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1]<br>TRANSFORM[Right Fingers Main; inf=1] |
| Right Fingers Main | Right Finger Rotation | Right Arm Fingers | True | False | (-1.3, 0, 2.45) | (-1.6, 0, 2.45) | -0 | 0.3 | QUATERNION | — |
| Right Arm Twist | Right Arm Wrist Control | Right Arm | True | False | (-1.6, 0, 2.2) | (-1.9, 0, 2.2) | 0 | 0.3 | QUATERNION | — |
| Right Arm IK Target | Right Arm Wrist Control | Internal | True | False | (-1.6, 0, 2.2) | (-1.9, 0, 2.2) | 0 | 0.3 | QUATERNION | — |
| Right Hand Rotation | Right Arm Lower Deform | Right Arm Fingers | True | False | (-1.35, -1e-07, 2.2) | (-1.55, -1e-07, 2.2) | -0 | 0.2 | QUATERNION | — |
| Right Finger ROT Internal | Right Arm Lower Deform | Internal | True | False | (-1.5, 0, 2.2) | (-1.7, 0, 2.2) | -0 | 0.2 | QUATERNION | COPY_ROTATION[Right Finger Rotation; inf=1] |
| Right Arm Bendy Head | Right Arm Upper Deform | Internal | True | False | (-0.4, 0, 2.2) | (-0.5, 0, 2.2) | -0 | 0.1 | QUATERNION | — |
| Right Arm BB | Right Arm Bendy Head | Internal | True | False | (-0.4, 0, 2.2) | (-1.4, -1e-07, 2.2) | 1e-07 | 1 | QUATERNION | STRETCH_TO[Right Arm Bendy Tail; inf=1] |
| Right Arm IK Pole Line | Right Arm Upper Deform | Right Arm IK | True | False | (-1, -1e-07, 2.2) | (-1, 0.8, 2.2) | -0 | 0.8 | QUATERNION | STRETCH_TO[Right Arm IK Pole; inf=1] |
| Head | Body Bendy Tail | Head | True | False | (0, 0, 2.4) | (0, 0, 3.2) | -0 | 0.8 | QUATERNION | — |
| Mouth | Head | MouthBones | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.67) | 2e-07 | 0.12 | QUATERNION | COPY_TRANSFORMS[Mouth HIDDEN; inf=0]<br>TRANSFORM[Deform Bone Display; inf=0] |
| Left Mouth Upper 2 | Mouth | MouthBonesTweaks | True | False | (0.14, -0.4, 2.55) | (0.14, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Upper; inf=0.66]<br>COPY_LOCATION[Mouth Left; inf=0.34]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Left Mouth Upper 1 | Mouth | MouthBonesTweaks | True | False | (0.07, -0.4, 2.55) | (0.07, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Upper; inf=0.905]<br>COPY_LOCATION[Mouth Left; inf=0.095]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Right Mouth Upper 2 | Mouth | MouthBonesTweaks | True | False | (-0.14, -0.4, 2.55) | (-0.14, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Upper; inf=0.66]<br>COPY_LOCATION[Mouth Right; inf=0.34]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Right Mouth Upper 1 | Mouth | MouthBonesTweaks | True | False | (-0.07, -0.4, 2.55) | (-0.07, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Upper; inf=0.905]<br>COPY_LOCATION[Mouth Right; inf=0.095]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Left Mouth Lower 2 | Mouth | MouthBonesTweaks | True | False | (0.14, -0.4, 2.55) | (0.14, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.66]<br>COPY_LOCATION[Mouth Left; inf=0.34]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Left Mouth Lower 1 | Mouth | MouthBonesTweaks | True | False | (0.07, -0.4, 2.55) | (0.07, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.905]<br>COPY_LOCATION[Mouth Left; inf=0.095]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Right Mouth Lower 2 | Mouth | MouthBonesTweaks | True | False | (-0.14, -0.4, 2.55) | (-0.14, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.66]<br>COPY_LOCATION[Mouth Right; inf=0.34]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Right Mouth Lower 1 | Mouth | MouthBonesTweaks | True | False | (-0.07, -0.4, 2.55) | (-0.07, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.905]<br>COPY_LOCATION[Mouth Right; inf=0.095]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Upper | Mouth | MouthBones | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Center Mouth Upper | Mouth Upper | MouthBonesTweaks | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Lower | Mouth | MouthBones | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Center Mouth Lower | Mouth Lower | MouthBonesTweaks | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Right | Mouth | MouthBones | True | False | (-0.21, -0.4, 2.55) | (-0.21, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Inner Right | Mouth Right | Internal | True | False | (-0.21, -0.4, 2.55) | (-0.126, -0.4, 2.55) | -0 | 0.0839999 | QUATERNION | DAMPED_TRACK[Mouth IK Target; inf=1] |
| Right Mouth Upper 3 | Mouth Inner Right | MouthBonesTweaks | True | False | (-0.21, -0.4, 2.55) | (-0.21, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Right Mouth Lower 3 | Mouth Inner Right | MouthBonesTweaks | True | False | (-0.21, -0.4, 2.55) | (-0.21, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Inner Right Override | Mouth Inner Right | Internal | True | False | (-0.21, -0.4, 2.55) | (-0.21, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | — |
| Mouth IK Target | Mouth | Internal | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1] |
| Mouth Left | Mouth | MouthBones | True | False | (0.21, -0.4, 2.55) | (0.21, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>TRANSFORM[Mouth Control; inf=1]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Inner Left | Mouth Left | Internal | True | False | (0.21, -0.4, 2.55) | (0.126, -0.4, 2.55) | 0 | 0.0839999 | QUATERNION | DAMPED_TRACK[Mouth IK Target; inf=1] |
| Left Mouth Upper 3 | Mouth Inner Left | MouthBonesTweaks | True | False | (0.21, -0.4, 2.55) | (0.21, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Left Mouth Lower 3 | Mouth Inner Left | MouthBonesTweaks | True | False | (0.21, -0.4, 2.55) | (0.21, -0.4, 2.62) | 0 | 0.0699999 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>COPY_LOCATION[Deform Bone Display; inf=0] |
| Mouth Inner Left Override | Mouth Inner Left | Internal | True | False | (0.21, -0.4, 2.55) | (0.21, -0.4, 2.634) | 0 | 0.0839999 | QUATERNION | — |
| Bone | Mouth | Tongue | True | False | (0, -0.1433, 2.53) | (0, -0.1433, 2.63) | 0 | 0.0999999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.517949]<br>DAMPED_TRACK[Mouth Lower; inf=0.815385] |
| Tongue Bendy Head | Bone | Tongue | True | False | (0, -0.04232, 2.53) | (0, -0.1433, 2.53) | 1e-07 | 0.100995 | QUATERNION | — |
| Tongue Bendy | Tongue Bendy Head | Internal | True | False | (0, -0.1433, 2.53) | (0, -0.3453, 2.53) | -0 | 0.201989 | QUATERNION | STRETCH_TO[Tongue Bendy Tail; inf=1] |
| Tongue Bendy Tail | Bone | Tongue | True | False | (0, -0.3453, 2.53) | (0, -0.4463, 2.53) | 1e-07 | 0.100995 | QUATERNION | — |
| Cartoon Mouth Main | Mouth | Cartoon Mouth | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.69) | 0 | 0.14 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>TRANSFORM[Mouth Control; inf=0] |
| Right Cartoon Mouth 2 | Cartoon Mouth Main | Cartoon Mouth | True | False | (-0.21, -0.4, 2.55) | (-0.21, -0.4, 2.634) | 0 | 0.0840001 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>TRANSFORM[Mouth Control; inf=0] |
| Right Cartoon Mouth 1 | Cartoon Mouth Main | Cartoon Mouth | True | False | (-0.105, -0.4, 2.55) | (-0.105, -0.4, 2.634) | 0 | 0.0840001 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>TRANSFORM[Mouth Control; inf=0] |
| Center Cartoon Mout | Cartoon Mouth Main | Cartoon Mouth | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.634) | 0 | 0.0840001 | QUATERNION | — |
| Left Cartoon Mouth 2 | Cartoon Mouth Main | Cartoon Mouth | True | False | (0.21, -0.4, 2.55) | (0.21, -0.4, 2.634) | 0 | 0.0840001 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>TRANSFORM[Mouth Control; inf=0] |
| Left Cartoon Mouth 1 | Cartoon Mouth Main | Cartoon Mouth | True | False | (0.105, -0.4, 2.55) | (0.105, -0.4, 2.634) | 0 | 0.0840001 | QUATERNION | TRANSFORM[Mouth Control; inf=0]<br>TRANSFORM[Mouth Control; inf=0] |
| cartoon_mouth_sub_parent | Cartoon Mouth Main | Internal | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.69) | 0 | 0.14 | QUATERNION | — |
| Teeth Upper | Mouth | Internal | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.641) | 0 | 0.0909999 | QUATERNION | COPY_LOCATION[Teeth Upper M; inf=1]<br>COPY_SCALE[Teeth Upper M; inf=1]<br>COPY_ROTATION[Teeth Upper M; inf=1] |
| Teeth Lower | Mouth | Internal | True | False | (0, -0.4, 2.55) | (0, -0.4, 2.641) | 0 | 0.0909999 | QUATERNION | COPY_LOCATION[Teeth Lower M; inf=1]<br>COPY_SCALE[Teeth Lower M; inf=1]<br>COPY_ROTATION[Teeth Lower M; inf=1] |
| Eye Position | Head | MiscEyes | True | False | (0, -0.4, 2.75) | (0, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | — |
| Left Eye | Eye Position | Eyes | True | False | (0.2, -0.4, 2.75) | (0.2, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | — |
| Left Eye Internal | Left Eye | Internal | True | False | (0.2, -0.4, 2.75) | (0.2, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Left Iris; inf=0] |
| Left Eye Middle 1 | Left Eye Internal | Eye Tweaks | True | False | (0.3, -0.4, 2.75) | (0.3, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Left Eye Blink; inf=1]<br>TRANSFORM[Left Iris; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eye Widen Left; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 3; inf=0] |
| Left Eye Middle 2 | Left Eye Internal | Eye Tweaks | True | False | (0.1, -0.4, 2.75) | (0.1, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Left Eye Blink; inf=1]<br>TRANSFORM[Left Iris; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eye Widen Left; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 1; inf=0] |
| Left Eye Upper | Left Eye Internal | Eyes | True | False | (0.2, -0.4, 2.8) | (0.2, -0.4, 2.92) | -0 | 0.12 | QUATERNION | TRANSFORM[Left Eye Blink; inf=1]<br>TRANSFORM[Left Iris; inf=0]<br>COPY_LOCATION[Eyebrow Pos; inf=0]<br>TRANSFORM[Left Eyebrow Internal; inf=0]<br>TRANSFORM[Left Eyebrow Internal; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1] |
| Left Eye Upper 2 | Left Eye Upper | Eye Tweaks | True | False | (0.2, -0.4, 2.8) | (0.2, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Left Iris; inf=0]<br>COPY_LOCATION[Left Eyebrow Bend; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 2; inf=0] |
| Left Eye Upper 1 | Left Eye Upper | Eye Tweaks | True | False | (0.3, -0.4, 2.8) | (0.3, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 3; inf=0] |
| Left Eye Upper 3 | Left Eye Upper | Eye Tweaks | True | False | (0.1, -0.4, 2.8) | (0.1, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 1; inf=0] |
| Left Eye Lower | Left Eye Internal | Eyes | True | False | (0.2, -0.4, 2.7) | (0.2, -0.4, 2.82) | -0 | 0.12 | QUATERNION | TRANSFORM[Left Eye Blink; inf=0.4]<br>TRANSFORM[Left Iris; inf=0]<br>TRANSFORM[Mouth Left; inf=0]<br>TRANSFORM[Mouth Left; inf=0]<br>TRANSFORM[Eyelid Lower Control; inf=1] |
| Left Eye Lower 3 | Left Eye Lower | Eye Tweaks | True | False | (0.1, -0.4, 2.7) | (0.1, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 1; inf=0] |
| Left Eye Lower 1 | Left Eye Lower | Eye Tweaks | True | False | (0.3, -0.4, 2.7) | (0.3, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 3; inf=0] |
| Left Eye Lower 2 | Left Eye Lower | Eye Tweaks | True | False | (0.2, -0.4, 2.7) | (0.2, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Left Iris; inf=0]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink Pos 2; inf=0] |
| Left Eye Blink Pos 1 | Left Eye Internal | Blink Pos | True | False | (0.1, -0.4, 2.7) | (0.1, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Left Eye Blink Pos 3 | Left Eye Internal | Blink Pos | True | False | (0.3, -0.4, 2.7) | (0.3, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Left Eye Blink Pos 2 | Left Eye Internal | Blink Pos | True | False | (0.2, -0.4, 2.7) | (0.2, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Eye Widen Left | Left Eye Internal | Eyes | True | False | (0.2, -0.4, 2.75) | (0.2, -0.4, 2.82) | -0 | 0.0699999 | QUATERNION | COPY_SCALE[Eye Widen; inf=1] |
| Left Eyeshape | Left Eye Internal | Eyeshape | True | False | (0.2, -0.4, 2.75) | (0.2, -0.52, 2.75) | 3.14159 | 0.12 | QUATERNION | — |
| Left Iris | Left Eye | Eyes | True | False | (0.15, -0.4, 2.75) | (0.15, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Eyes; inf=1]<br>TRANSFORM[Eyes; inf=1]<br>COPY_SCALE[Eyes; inf=1]<br>TRANSFORM[eye tracker internal; inf=0]<br>TRANSFORM[Eye Tracker; inf=0]<br>COPY_SCALE[Eye Tracker; inf=0]<br>LIMIT_LOCATION[; inf=1] |
| Right Eye | Eye Position | Eyes | True | False | (-0.2, -0.4, 2.75) | (-0.2, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | — |
| Right Eye Internal | Right Eye | Internal | True | False | (-0.2, -0.4, 2.75) | (-0.2, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Iris; inf=0] |
| Right Eye Middle 1 | Right Eye Internal | Eye Tweaks | True | False | (-0.3, -0.4, 2.75) | (-0.3, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Eye Blink; inf=1]<br>TRANSFORM[Right Iris; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eye Widen Right; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 3; inf=0] |
| Right Eye Middle 2 | Right Eye Internal | Eye Tweaks | True | False | (-0.1, -0.4, 2.75) | (-0.1, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Eye Blink; inf=1]<br>TRANSFORM[Right Iris; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eye Widen Right; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 1; inf=0] |
| Right Eye Upper | Right Eye Internal | Eyes | True | False | (-0.2, -0.4, 2.8) | (-0.2, -0.4, 2.92) | -0 | 0.12 | QUATERNION | TRANSFORM[Right Eye Blink; inf=1]<br>TRANSFORM[Right Iris; inf=0]<br>COPY_LOCATION[Eyebrow Pos; inf=0]<br>TRANSFORM[Right Eyebrow Internal; inf=0]<br>TRANSFORM[Right Eyebrow Internal; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1] |
| Right Eye Upper 2 | Right Eye Upper | Eye Tweaks | True | False | (-0.2, -0.4, 2.8) | (-0.2, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Iris; inf=0]<br>COPY_LOCATION[Right Eyebrow Bend; inf=0]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 2; inf=0] |
| Right Eye Upper 1 | Right Eye Upper | Eye Tweaks | True | False | (-0.3, -0.4, 2.8) | (-0.3, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 3; inf=0] |
| Right Eye Upper 3 | Right Eye Upper | Eye Tweaks | True | False | (-0.1, -0.4, 2.8) | (-0.1, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Upper Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 1; inf=0] |
| Right Eye Lower | Right Eye Internal | Eyes | True | False | (-0.2, -0.4, 2.7) | (-0.2, -0.4, 2.82) | -0 | 0.12 | QUATERNION | TRANSFORM[Right Eye Blink; inf=0.4]<br>TRANSFORM[Right Iris; inf=0]<br>TRANSFORM[Mouth Right; inf=0]<br>TRANSFORM[Mouth Right; inf=0]<br>TRANSFORM[Eyelid Lower Control; inf=1] |
| Right Eye Lower 3 | Right Eye Lower | Eye Tweaks | True | False | (-0.1, -0.4, 2.7) | (-0.1, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 1; inf=0] |
| Right Eye Lower 1 | Right Eye Lower | Eye Tweaks | True | False | (-0.3, -0.4, 2.7) | (-0.3, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 3; inf=0] |
| Right Eye Lower 2 | Right Eye Lower | Eye Tweaks | True | False | (-0.2, -0.4, 2.7) | (-0.2, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Right Iris; inf=0]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>TRANSFORM[Eyelid Lower Control; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink Pos 2; inf=0] |
| Right Eye Blink Pos 1 | Right Eye Internal | Blink Pos | True | False | (-0.1, -0.4, 2.7) | (-0.1, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Right Eye Blink Pos 3 | Right Eye Internal | Blink Pos | True | False | (-0.3, -0.4, 2.7) | (-0.3, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Right Eye Blink Pos 2 | Right Eye Internal | Blink Pos | True | False | (-0.2, -0.4, 2.7) | (-0.2, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | TRANSFORM[Root; inf=0.2] |
| Eye Widen Right | Right Eye Internal | Eyes | True | False | (-0.2, -0.4, 2.75) | (-0.2, -0.4, 2.82) | -0 | 0.0699999 | QUATERNION | COPY_SCALE[Eye Widen; inf=1] |
| Right Eyeshape | Right Eye Internal | Eyeshape | True | False | (-0.2, -0.4, 2.75) | (-0.2, -0.52, 2.75) | -3.14159 | 0.12 | QUATERNION | — |
| Right Iris | Right Eye | Eyes | True | False | (-0.15, -0.4, 2.75) | (-0.15, -0.4, 2.85) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Eyes; inf=1]<br>TRANSFORM[Eyes; inf=1]<br>COPY_SCALE[Eyes; inf=1]<br>TRANSFORM[eye tracker internal; inf=0]<br>TRANSFORM[Eye Tracker; inf=0]<br>COPY_SCALE[Eye Tracker; inf=0]<br>LIMIT_LOCATION[; inf=1] |
| Left Eye Side Fix 1 | Eye Position | Internal | True | False | (0.4, -0.4, 2.8) | (0.4, -0.4, 2.85) | -0 | 0.05 | QUATERNION | COPY_LOCATION[Left Eye Upper; inf=1] |
| Left Eye Side Fix 2 | Eye Position | Internal | True | False | (0.4, -0.4, 2.75) | (0.4, -0.4, 2.8) | -0 | 0.05 | QUATERNION | — |
| Left Eye Side Fix 3 | Eye Position | Internal | True | False | (0.4, -0.4, 2.7) | (0.4, -0.4, 2.75) | -0 | 0.05 | QUATERNION | COPY_LOCATION[Left Eye Lower; inf=1] |
| Right Eye Side Fix 1 | Eye Position | Internal | True | False | (-0.4, -0.4, 2.8) | (-0.4, -0.4, 2.85) | -0 | 0.05 | QUATERNION | COPY_LOCATION[Right Eye Upper; inf=1] |
| Right Eye Side Fix 2 | Eye Position | Internal | True | False | (-0.4, -0.4, 2.75) | (-0.4, -0.4, 2.8) | -0 | 0.05 | QUATERNION | — |
| Right Eye Side Fix 3 | Eye Position | Internal | True | False | (-0.4, -0.4, 2.7) | (-0.4, -0.4, 2.75) | -0 | 0.05 | QUATERNION | COPY_LOCATION[Right Eye Lower; inf=1] |
| Eyebrow Pos | Eye Position | MiscEyes | True | False | (0, -0.4, 2.85) | (0, -0.4, 2.95) | -0 | 0.0999999 | QUATERNION | — |
| Eyebrow Rot | Eyebrow Pos | Internal | True | False | (0, -0.4, 2.85) | (0, -0.5, 2.85) | 1e-07 | 0.0999999 | QUATERNION | TRANSFORM[Eyebrows; inf=1] |
| Left Eyebrow Internal | Eyebrow Rot | Internal | True | False | (0.3153, -0.4002, 2.85) | (0.08471, -0.4002, 2.85) | 0 | 0.230579 | QUATERNION | TRANSFORM[Eyebrows; inf=1]<br>DAMPED_TRACK[Eyebrows; inf=1]<br>TRANSFORM[Left Eye Blink; inf=1]<br>TRANSFORM[Left Eye Blink; inf=0.8] |
| Left Eyebrow | Left Eyebrow Internal | MiscEyes | True | False | (0.2, -0.4002, 2.85) | (0.2, -0.4002, 3.081) | -1e-07 | 0.230579 | QUATERNION | — |
| Left Eyebrow Bendy Tail | Left Eyebrow | Internal | True | False | (0.08471, -0.4002, 2.85) | (-0.03058, -0.4002, 2.85) | -0 | 0.115289 | QUATERNION | DAMPED_TRACK[Left Eyebrow Bend; inf=1] |
| Left Eyebrow Bendy Head.001 | Left Eyebrow | Internal | True | False | (0.3153, -0.4002, 2.85) | (0.4306, -0.4002, 2.85) | 0 | 0.115289 | QUATERNION | DAMPED_TRACK[Left Eyebrow Bend; inf=1] |
| Left Eyebrow Bendy Head | Left Eyebrow Bendy Head.001 | Internal | True | False | (0.4306, -0.4002, 2.85) | (0.3153, -0.4002, 2.85) | -0 | 0.115289 | QUATERNION | — |
| Left Eyebrow Bendy | Left Eyebrow Bendy Head | Internal | True | False | (0.3153, -0.4002, 2.85) | (0.08471, -0.4002, 2.85) | -0 | 0.230579 | QUATERNION | STRETCH_TO[Left Eyebrow Bendy Tail; inf=1] |
| Left Eyebrow Bend | Left Eyebrow | MiscEyes | True | False | (0.2, -0.4002, 2.85) | (0.2, -0.4002, 2.93) | 0 | 0.0799999 | QUATERNION | TRANSFORM[Eyebrows; inf=1]<br>TRANSFORM[Eyebrows; inf=1] |
| Right Eyebrow Internal | Eyebrow Rot | Internal | True | False | (-0.3153, -0.4002, 2.85) | (-0.08471, -0.4002, 2.85) | 0 | 0.230579 | QUATERNION | TRANSFORM[Eyebrows; inf=1]<br>DAMPED_TRACK[Eyebrows; inf=1]<br>TRANSFORM[Right Eye Blink; inf=1]<br>TRANSFORM[Right Eye Blink; inf=0.8] |
| Right Eyebrow | Right Eyebrow Internal | MiscEyes | True | False | (-0.2, -0.4002, 2.85) | (-0.2, -0.4002, 3.081) | 1e-07 | 0.230579 | QUATERNION | — |
| Right Eyebrow Bendy Tail | Right Eyebrow | Internal | True | False | (-0.08471, -0.4002, 2.85) | (0.03058, -0.4002, 2.85) | 0 | 0.115289 | QUATERNION | DAMPED_TRACK[Right Eyebrow Bend; inf=1] |
| Right Eyebrow Bendy Head.001 | Right Eyebrow | Internal | True | False | (-0.3153, -0.4002, 2.85) | (-0.4306, -0.4002, 2.85) | -0 | 0.115289 | QUATERNION | DAMPED_TRACK[Right Eyebrow Bend; inf=1] |
| Right Eyebrow Bendy Head | Right Eyebrow Bendy Head.001 | Internal | True | False | (-0.4306, -0.4002, 2.85) | (-0.3153, -0.4002, 2.85) | 0 | 0.115289 | QUATERNION | — |
| Right Eyebrow Bendy | Right Eyebrow Bendy Head | Internal | True | False | (-0.3153, -0.4002, 2.85) | (-0.08471, -0.4002, 2.85) | 0 | 0.230579 | QUATERNION | STRETCH_TO[Right Eyebrow Bendy Tail; inf=1] |
| Right Eyebrow Bend | Right Eyebrow | MiscEyes | True | False | (-0.2, -0.4002, 2.85) | (-0.2, -0.4002, 2.93) | -0 | 0.0799999 | QUATERNION | TRANSFORM[Eyebrows; inf=1]<br>TRANSFORM[Eyebrows; inf=1] |
| Eyebrows | Eyebrow Pos | MiscEyes | True | False | (0, -0.4002, 2.85) | (0, -0.4002, 2.94) | -0 | 0.0899999 | QUATERNION | — |
| Eyes | Eye Position | MainEyeControl | True | False | (0, -0.4344, 2.75) | (0, -0.4344, 2.85) | -0 | 0.0999999 | QUATERNION | — |
| eye tracker internal | Eye Position | Internal | True | False | (0, -0.4, 2.75) | (0, -0.6, 2.75) | 1e-07 | 0.2 | QUATERNION | DAMPED_TRACK[Eye Tracker; inf=1] |
| eye tracker line | Eye Position | Eyetracker | True | False | (0, -0.4, 2.75) | (0, -1.134, 2.75) | 1e-07 | 0.734397 | QUATERNION | STRETCH_TO[Eye Tracker; inf=1] |
| Eyelid Upper Control | Eye Position | MiscEyes | True | False | (0, -0.4, 2.8) | (0, -0.4, 2.9) | -0 | 0.0999999 | QUATERNION | — |
| Eyelid Lower Control | Eye Position | MiscEyes | True | False | (0, -0.4, 2.7) | (0, -0.4, 2.8) | -0 | 0.0999999 | QUATERNION | — |
| Eye Widen | Eye Position | Eyes | True | False | (0, -0.4, 2.75) | (0, -0.4, 2.82) | -0 | 0.0699999 | QUATERNION | — |
| Left Eye fix upper 1 | Head | Internal | True | False | (0.3, -0.4, 3) | (0.3, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Left Eye Upper; inf=0.5]<br>COPY_LOCATION[Left Eye Upper 1; inf=0.5]<br>COPY_LOCATION[Left Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Left Eye fix upper 2 | Head | Internal | True | False | (0.2, -0.4, 3) | (0.2, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Left Eye Upper; inf=0.5]<br>COPY_LOCATION[Left Eye Upper 2; inf=0.5]<br>COPY_LOCATION[Left Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Left Eye fix upper 3 | Head | Internal | True | False | (0.1, -0.4, 3) | (0.1, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Left Eye Upper; inf=0.5]<br>COPY_LOCATION[Left Eye Upper 3; inf=0.5]<br>COPY_LOCATION[Left Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Right Eye fix upper 1 | Head | Internal | True | False | (-0.3, -0.4, 3) | (-0.3, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Right Eye Upper; inf=0.5]<br>COPY_LOCATION[Right Eye Upper 1; inf=0.5]<br>COPY_LOCATION[Right Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Right Eye fix upper 2 | Head | Internal | True | False | (-0.2, -0.4, 3) | (-0.2, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Right Eye Upper; inf=0.5]<br>COPY_LOCATION[Right Eye Upper 2; inf=0.5]<br>COPY_LOCATION[Right Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Right Eye fix upper 3 | Head | Internal | True | False | (-0.1, -0.4, 3) | (-0.1, -0.4, 3.1) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Right Eye Upper; inf=0.5]<br>COPY_LOCATION[Right Eye Upper 3; inf=0.5]<br>COPY_LOCATION[Right Eye; inf=0.5]<br>COPY_LOCATION[Eye Position; inf=0.5] |
| Jaw | Head | Facial | True | False | (0, -0.4, 2.4) | (0, -0.4, 2.5) | -0 | 0.0999999 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.3]<br>LIMIT_LOCATION[; inf=1] |
| Jaw Right Bendy Tail | Jaw | Internal | True | False | (0, -0.4, 2.4) | (0.2, -0.4, 2.4) | 2e-07 | 0.2 | QUATERNION | — |
| Jaw Left Bendy Tail | Jaw | Internal | True | False | (0, -0.4, 2.4) | (-0.2, -0.4, 2.4) | 0 | 0.2 | QUATERNION | — |
| Head Squish Internal | Head | Internal | True | False | (0, 0, 3.2) | (0, 0, 3.5) | -0 | 0.3 | QUATERNION | COPY_ROTATION[Head Squish; inf=1]<br>TRANSFORM[Head Squish; inf=1]<br>COPY_LOCATION[Head Squish; inf=1] |
| Blush | Head | Blush | True | False | (-0, -0.4, 2.627) | (-0, -0.55, 2.627) | 3.14159 | 0.15 | QUATERNION | — |
| Teeth Upper M | Head | Facial Panel | True | False | (2.12, -0.3, 2.97) | (2.12, -0.3, 3.27) | -0 | 0.3 | QUATERNION | TRANSFORM[Mouth Control; inf=1] |
| Teeth Lower M | Head | Facial Panel | True | False | (2.12, -0.3, 2.85) | (2.12, -0.3, 3.15) | -0 | 0.3 | QUATERNION | COPY_LOCATION[Mouth Lower; inf=0.8]<br>FLOOR[Teeth Upper M; inf=1] |
| Face Panel | Head | Facial Panel | True | False | (1.1, -0.3, 2.9) | (1.1, -0.3, 3.3) | -0 | 0.4 | QUATERNION | — |
| Round Mouth Left | Face Panel | Facial Panel | True | False | (1.86, -0.3, 2.8) | (1.86, -0.3, 2.86) | -0 | 0.0599999 | QUATERNION | LIMIT_LOCATION[; inf=1] |
| Round Mouth Right | Face Panel | Facial Panel | True | False | (1.71, -0.3, 2.8) | (1.71, -0.3, 2.86) | -0 | 0.0599999 | QUATERNION | LIMIT_LOCATION[; inf=1] |
| Left Eye Blink | Face Panel | Facial Panel | True | False | (0.71, -0.3, 2.91) | (0.71, -0.3, 3.01) | -0 | 0.0999999 | QUATERNION | LIMIT_LOCATION[; inf=1]<br>COPY_TRANSFORMS[Left Eye Blink HIDDEN; inf=0] |
| Mouth Control | Face Panel | Facial Panel | True | False | (1.25, -0.3, 2.95) | (1.25, -0.3, 3.25) | -0 | 0.3 | QUATERNION | LIMIT_LOCATION[; inf=1]<br>LIMIT_SCALE[; inf=1]<br>COPY_TRANSFORMS[Mouth Control HIDDEN; inf=0] |
| Right Eye Blink | Face Panel | Facial Panel | True | False | (0.56, -0.3, 2.91) | (0.56, -0.3, 3.01) | -0 | 0.0999999 | QUATERNION | LIMIT_LOCATION[; inf=1]<br>COPY_TRANSFORMS[Right Eye Blink HIDDEN; inf=0] |
| F_Emote | Face Panel | Facial Panel | True | False | (1.71, -0.3, 3.11) | (1.71, -0.3, 3.17) | -0 | 0.0599999 | QUATERNION | LIMIT_LOCATION[; inf=1] |
| Mouth Control HIDDEN | Face Panel | Internal | True | False | (1.25, -0.3, 2.95) | (1.25, -0.3, 3.25) | -0 | 0.3 | QUATERNION | LIMIT_LOCATION[; inf=1]<br>LIMIT_SCALE[; inf=1] |
| Left Eye Blink HIDDEN | Face Panel | Internal | True | False | (0.71, -0.3, 2.71) | (0.71, -0.3, 2.81) | -0 | 0.0999999 | QUATERNION | — |
| Right Eye Blink HIDDEN | Face Panel | Internal | True | False | (0.56, -0.3, 2.71) | (0.56, -0.3, 2.81) | -0 | 0.0999999 | QUATERNION | — |
| Anger | Head | Anger | True | False | (0.3, -0.4, 3.027) | (0.3, -0.55, 3.027) | 3.14159 | 0.15 | QUATERNION | — |
| Anger Tweak | Anger | Anger | True | False | (0.336, -0.4128, 2.991) | (0.336, -0.5128, 2.991) | 3.14159 | 0.0999999 | QUATERNION | — |
| Mouth HIDDEN | Head | Internal | True | False | (0, -0.4, 2.435) | (0, -0.4, 2.535) | -0 | 0.0999999 | QUATERNION | — |
| Head Squish | Head | Head | True | False | (0, 0, 3.2) | (0, 0, 3.5) | -0 | 0.3 | QUATERNION | — |
| Breathing Bone | Body Top Bend | Body | True | False | (0, -0.2, 2) | (0, -0.2, 2.4) | -0 | 0.4 | QUATERNION | LIMIT_LOCATION[; inf=1] |
| Hip | Body | Body | True | False | (0, 0, 1.5) | (-1e-07, 0, 1.08) | -1e-07 | 0.42 | QUATERNION | — |
| Body Bendy Head | Hip | Body Tweak | True | False | (0, 0, 0.6) | (0, 0, 1.2) | -1e-07 | 0.6 | QUATERNION | — |
| Body Bendy | Body Bendy Head | Internal | True | False | (0, 0, 1.2) | (0, 0, 2.4) | -0 | 1.2 | QUATERNION | STRETCH_TO[Body Bendy Tail; inf=1] |
| Left Leg Upper IK Parent | Body Bendy Head | Left Leg IK | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.6) | -1e-07 | 0.6 | QUATERNION | — |
| Left Leg Stretch | Left Leg Upper IK Parent | Internal | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.2) | -1.5708 | 1 | QUATERNION | STRETCH_TO[Left Leg Inner IK; inf=1]<br>LIMIT_SCALE[; inf=1] |
| Left Leg Upper Deform | Left Leg Stretch | Internal | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.6) | 0 | 0.6 | QUATERNION | COPY_TRANSFORMS[Left Leg Upper FK; inf=0]<br>COPY_TRANSFORMS[Left Leg Upper IK; inf=1] |
| Left Leg Spline | Left Leg Upper Deform | Internal | True | False | (0.2, 0, 1.2) | (0.2, 0, 1.1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 1; inf=1] |
| Left Leg Spline.001 | Left Leg Spline | Internal | True | True | (0.2, 0, 1.1) | (0.2, 0, 1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 2; inf=1]<br>COPY_ROTATION[Left Leg Tweak 1; inf=0.666667] |
| Left Leg Spline.002 | Left Leg Spline.001 | Internal | True | True | (0.2, 0, 1) | (0.2, 0, 0.9) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 2; inf=1]<br>COPY_ROTATION[Left Leg Tweak 1; inf=0.333333] |
| Left Leg Spline.003 | Left Leg Spline.002 | Internal | True | True | (0.2, 0, 0.9) | (0.2, 0, 0.8) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 2; inf=1] |
| Left Leg Spline.004 | Left Leg Spline.003 | Internal | True | True | (0.2, 0, 0.8) | (0.2, 0, 0.7) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 3; inf=1]<br>COPY_ROTATION[Left Leg Tweak 2; inf=0.666667] |
| Left Leg Spline.005 | Left Leg Spline.004 | Internal | True | True | (0.2, 0, 0.7) | (0.2, 0, 0.6) | -1.5708 | 0.1 | QUATERNION | SPLINE_IK[Left Leg Spline Upper; inf=1]<br>COPY_ROTATION[Left Leg Tweak 3; inf=1]<br>COPY_ROTATION[Left Leg Tweak 2; inf=0.333333] |
| Left Leg Spline.006 | Left Leg Spline.005 | Internal | True | True | (0.2, 0, 0.6) | (0.2, 0, 0.5) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 4; inf=1]<br>COPY_ROTATION[Left Leg Tweak 3; inf=0.666667] |
| Left Leg Spline.007 | Left Leg Spline.006 | Internal | True | True | (0.2, 0, 0.5) | (0.2, 0, 0.4) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 4; inf=1]<br>COPY_ROTATION[Left Leg Tweak 3; inf=0.333333] |
| Left Leg Spline.008 | Left Leg Spline.007 | Internal | True | True | (0.2, 0, 0.4) | (0.2, 0, 0.3) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 4; inf=1] |
| Left Leg Spline.009 | Left Leg Spline.008 | Internal | True | True | (0.2, 0, 0.3) | (0.2, 0, 0.2) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 6; inf=1]<br>COPY_ROTATION[Left Leg Tweak 4; inf=0.666667] |
| Left Leg Spline.010 | Left Leg Spline.009 | Internal | True | True | (0.2, 0, 0.2) | (0.2, 0, 0.1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Left Leg Tweak 6; inf=1]<br>COPY_ROTATION[Left Leg Tweak 4; inf=0.333333] |
| Left Leg Spline.011 | Left Leg Spline.010 | Internal | True | True | (0.2, 0, 0.1) | (0.2, 0, -2e-07) | -1.5708 | 0.1 | QUATERNION | SPLINE_IK[Left Leg Spline Lower; inf=1]<br>COPY_ROTATION[Left Leg Tweak 6; inf=1] |
| Left Leg Tweak 1 | Left Leg Upper Deform | Left Leg Tweak | True | False | (0.2, -0, 1.2) | (0.2, -0, 1) | -1.5708 | 0.2 | QUATERNION | — |
| Left Leg Tweak 2 | Left Leg Upper Deform | Left Leg Tweak | True | False | (0.2, -0, 0.9) | (0.2, -0, 0.7) | -1.5708 | 0.2 | QUATERNION | — |
| Left Leg Lower Deform | Left Leg Upper Deform | Internal | True | True | (0.2, -0, 0.6) | (0.2, -0, 0.2) | 0 | 0.4 | QUATERNION | COPY_TRANSFORMS[Left Leg Lower FK; inf=0]<br>COPY_TRANSFORMS[Left Leg Lower IK; inf=1] |
| Left Leg Bendy Tail | Left Leg Lower Deform | Internal | True | False | (0.2, -0, 0.2) | (0.2, -0, 0.14) | -1.5708 | 0.06 | QUATERNION | — |
| Left Leg Ankle Control | Left Leg Lower Deform | Left Leg FK | True | False | (0.2, -0, 0.2) | (0.2, -0, -1e-07) | -1.5708 | 0.2 | QUATERNION | COPY_ROTATION[Left Leg Inner IK; inf=1]<br>COPY_SCALE[Root; inf=1] |
| Left Leg Tweak 6 | Left Leg Ankle Control | Left Leg Tweak | True | False | (0.2, 0, 0) | (0.2, 0, -0.2) | -1.5708 | 0.2 | QUATERNION | — |
| Left Leg Twist | Left Leg Ankle Control | Left Leg | True | False | (0.2, 0, 0) | (0.2, 0, -0.2) | -1.5708 | 0.2 | QUATERNION | — |
| Left Leg IK Target | Left Leg Ankle Control | Internal | True | False | (0.2, 0.2, 0) | (0.2, 0.2, 0.4) | -1e-07 | 0.4 | QUATERNION | — |
| Left Leg Bendy Head | Left Leg Upper Deform | Internal | True | False | (0.2, 0, 1.2) | (0.2, 0, 1.1) | -1.5708 | 0.1 | QUATERNION | — |
| Left Leg BB | Left Leg Bendy Head | Internal | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.2) | -1.5708 | 1 | QUATERNION | STRETCH_TO[Left Leg Bendy Tail; inf=1] |
| Left Leg Upper IK | Left Leg Stretch | Internal | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.6) | 0 | 0.6 | QUATERNION | IK[Left Leg IK Pole; inf=1] |
| Left Leg Lower IK | Left Leg Upper IK | Internal | True | True | (0.2, -0, 0.6) | (0.2, -0, 0.2) | 0 | 0.4 | QUATERNION | IK[Left Leg Inner IK; inf=1] |
| Right Leg Upper IK Parent | Body Bendy Head | Right Leg IK | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.6) | -1e-07 | 0.6 | QUATERNION | — |
| Right Leg Stretch | Right Leg Upper IK Parent | Internal | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.2) | -1.5708 | 1 | QUATERNION | STRETCH_TO[Right Leg Inner IK; inf=1]<br>LIMIT_SCALE[; inf=1] |
| Right Leg Upper Deform | Right Leg Stretch | Internal | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.6) | 0 | 0.6 | QUATERNION | COPY_TRANSFORMS[Right Leg Upper FK; inf=0]<br>COPY_TRANSFORMS[Right Leg Upper IK; inf=1] |
| Right Leg Spline | Right Leg Upper Deform | Internal | True | False | (-0.2, 0, 1.2) | (-0.2, 0, 1.1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 1; inf=1] |
| Right Leg Spline.001 | Right Leg Spline | Internal | True | True | (-0.2, 0, 1.1) | (-0.2, 0, 1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 2; inf=1]<br>COPY_ROTATION[Right Leg Tweak 1; inf=0.666667] |
| Right Leg Spline.002 | Right Leg Spline.001 | Internal | True | True | (-0.2, 0, 1) | (-0.2, 0, 0.9) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 2; inf=1]<br>COPY_ROTATION[Right Leg Tweak 1; inf=0.333333] |
| Right Leg Spline.003 | Right Leg Spline.002 | Internal | True | True | (-0.2, 0, 0.9) | (-0.2, 0, 0.8) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 2; inf=1] |
| Right Leg Spline.004 | Right Leg Spline.003 | Internal | True | True | (-0.2, 0, 0.8) | (-0.2, 0, 0.7) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 3; inf=1]<br>COPY_ROTATION[Right Leg Tweak 2; inf=0.666667] |
| Right Leg Spline.005 | Right Leg Spline.004 | Internal | True | True | (-0.2, 0, 0.7) | (-0.2, 0, 0.6) | -1.5708 | 0.1 | QUATERNION | SPLINE_IK[Right Leg Spline Upper; inf=1]<br>COPY_ROTATION[Right Leg Tweak 3; inf=1]<br>COPY_ROTATION[Right Leg Tweak 2; inf=0.333333] |
| Right Leg Spline.006 | Right Leg Spline.005 | Internal | True | True | (-0.2, 0, 0.6) | (-0.2, 0, 0.5) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 4; inf=1]<br>COPY_ROTATION[Right Leg Tweak 3; inf=0.666667] |
| Right Leg Spline.007 | Right Leg Spline.006 | Internal | True | True | (-0.2, 0, 0.5) | (-0.2, 0, 0.4) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 4; inf=1]<br>COPY_ROTATION[Right Leg Tweak 3; inf=0.333333] |
| Right Leg Spline.008 | Right Leg Spline.007 | Internal | True | True | (-0.2, 0, 0.4) | (-0.2, 0, 0.3) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 4; inf=1] |
| Right Leg Spline.009 | Right Leg Spline.008 | Internal | True | True | (-0.2, 0, 0.3) | (-0.2, 0, 0.2) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 6; inf=1]<br>COPY_ROTATION[Right Leg Tweak 4; inf=0.666667] |
| Right Leg Spline.010 | Right Leg Spline.009 | Internal | True | True | (-0.2, 0, 0.2) | (-0.2, 0, 0.1) | -1.5708 | 0.1 | QUATERNION | COPY_ROTATION[Right Leg Tweak 6; inf=1]<br>COPY_ROTATION[Right Leg Tweak 4; inf=0.333333] |
| Right Leg Spline.011 | Right Leg Spline.010 | Internal | True | True | (-0.2, 0, 0.1) | (-0.2, 0, -2e-07) | -1.5708 | 0.1 | QUATERNION | SPLINE_IK[Right Leg Spline Lower; inf=1]<br>COPY_ROTATION[Right Leg Tweak 6; inf=1] |
| Right Leg Tweak 1 | Right Leg Upper Deform | Right Leg Tweak | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 1) | -1.5708 | 0.2 | QUATERNION | — |
| Right Leg Tweak 2 | Right Leg Upper Deform | Right Leg Tweak | True | False | (-0.2, -0, 0.9) | (-0.2, -0, 0.7) | -1.5708 | 0.2 | QUATERNION | — |
| Right Leg Lower Deform | Right Leg Upper Deform | Internal | True | True | (-0.2, -0, 0.6) | (-0.2, -0, 0.2) | 0 | 0.4 | QUATERNION | COPY_TRANSFORMS[Right Leg Lower FK; inf=0]<br>COPY_TRANSFORMS[Right Leg Lower IK; inf=1] |
| Right Leg Bendy Tail | Right Leg Lower Deform | Internal | True | False | (-0.2, -0, 0.2) | (-0.2, -0, 0.14) | -1.5708 | 0.06 | QUATERNION | — |
| Right Leg Ankle Control | Right Leg Lower Deform | Right Leg FK | True | False | (-0.2, -0, 0.2) | (-0.2, -0, -1e-07) | -1.5708 | 0.2 | QUATERNION | COPY_ROTATION[Right Leg Inner IK; inf=1]<br>COPY_SCALE[Root; inf=1] |
| Right Leg Tweak 6 | Right Leg Ankle Control | Right Leg Tweak | True | False | (-0.2, 0, 0) | (-0.2, 0, -0.2) | -1.5708 | 0.2 | QUATERNION | — |
| Right Leg Twist | Right Leg Ankle Control | Right Leg | True | False | (-0.2, 0, 0) | (-0.2, 0, -0.2) | 1.5708 | 0.2 | QUATERNION | — |
| Right Leg IK Target | Right Leg Ankle Control | Internal | True | False | (-0.2, 0.2, 0) | (-0.2, 0.2, 0.4) | -1e-07 | 0.4 | QUATERNION | — |
| Right Leg Bendy Head | Right Leg Upper Deform | Internal | True | False | (-0.2, 0, 1.2) | (-0.2, 0, 1.1) | -1.5708 | 0.1 | QUATERNION | — |
| Right Leg BB | Right Leg Bendy Head | Internal | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.2) | -1.5708 | 1 | QUATERNION | STRETCH_TO[Right Leg Bendy Tail; inf=1] |
| Right Leg Upper IK | Right Leg Stretch | Internal | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.6) | 0 | 0.6 | QUATERNION | IK[Right Leg IK Pole; inf=1] |
| Right Leg Lower IK | Right Leg Upper IK | Internal | True | True | (-0.2, -0, 0.6) | (-0.2, -0, 0.2) | 0 | 0.4 | QUATERNION | IK[Right Leg Inner IK; inf=1] |
| Right Leg Upper FK | Body Bendy Head | Right Leg FK | True | False | (-0.2, -0, 1.2) | (-0.2, -0, 0.6) | -1e-07 | 0.6 | QUATERNION | — |
| Right Leg Lower FK | Right Leg Upper FK | Right Leg FK | True | True | (-0.2, -0, 0.6) | (-0.2, -0, 0.2) | -0 | 0.4 | QUATERNION | LIMIT_ROTATION[; inf=1] |
| Right Leg IK Pole Target | Right Leg Lower FK | Internal | True | False | (-0.2, -0.7, 0.4) | (-0.2, -0.9, 0.4) | 3.14159 | 0.2 | QUATERNION | — |
| Left Leg Upper FK | Body Bendy Head | Left Leg FK | True | False | (0.2, -0, 1.2) | (0.2, -0, 0.6) | -1e-07 | 0.6 | QUATERNION | — |
| Left Leg Lower FK | Left Leg Upper FK | Left Leg FK | True | True | (0.2, -0, 0.6) | (0.2, -0, 0.2) | -0 | 0.4 | QUATERNION | LIMIT_ROTATION[; inf=1] |
| Left Leg IK Pole Target | Left Leg Lower FK | Internal | True | False | (0.2, -0.7, 0.4) | (0.2, -0.9, 0.4) | 3.14159 | 0.2 | QUATERNION | — |
| Eye Tracker | Root | Eyetracker | True | False | (0, -1.134, 2.75) | (0, -1.134, 2.85) | 0 | 0.0999999 | QUATERNION | — |
| Left Leg IK | — | Left Leg IK | True | False | (0.2, 0.2, 0) | (0.2, 0.2, 0.4) | -0 | 0.4 | QUATERNION | CHILD_OF[Root; inf=1]<br>CHILD_OF[Waist; inf=0]<br>CHILD_OF[Hip; inf=0]<br>CHILD_OF[root_scale; inf=0] |
| Left Leg Footroll Front Back2 | Left Leg IK | Internal | True | False | (0.4, 0.2, 0) | (0.4, 1e-07, 0) | 1e-07 | 0.2 | QUATERNION | COPY_ROTATION[Left Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Left Leg Footroll Front Back1 | Left Leg Footroll Front Back2 | Internal | True | False | (0, 0.2, 0) | (0, 1e-07, 0) | 0 | 0.2 | QUATERNION | COPY_ROTATION[Left Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Left Leg Footroll Front | Left Leg Footroll Front Back1 | Internal | True | False | (0.2, -0.2, 0) | (0.2, -1e-07, 0) | -0 | 0.2 | QUATERNION | COPY_ROTATION[Left Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Left Leg Inner IK | Left Leg Footroll Front | Internal | True | False | (0.2, -0, 0.2) | (0.2, -0, -1e-07) | -1.5708 | 0.2 | QUATERNION | — |
| Left Leg IK Pole | Left Leg IK | Left Leg IK | True | False | (0.2, -0.7, 0.4) | (0.2, -0.9, 0.4) | 3.14159 | 0.2 | QUATERNION | — |
| Left Leg IK Pole Internal | Left Leg IK Pole | Internal | True | False | (0.2, -0.7, 0.4) | (0.2, -0.9, 0.4) | 3.14159 | 0.2 | QUATERNION | COPY_ROTATION[Left Leg IK Pole Line; inf=1] |
| Left Leg Footroll | Left Leg IK | Left Leg IK | True | False | (0.2, 0.15, 0.05) | (0.2, 0.35, 0.05) | 0 | 0.2 | QUATERNION | — |
| Right Leg IK | — | Right Leg IK | True | False | (-0.2, 0.2, 0) | (-0.2, 0.2, 0.4) | -0 | 0.4 | QUATERNION | CHILD_OF[Root; inf=1]<br>CHILD_OF[Waist; inf=0]<br>CHILD_OF[Hip; inf=0]<br>CHILD_OF[root_scale; inf=0] |
| Right Leg Footroll Front Back2 | Right Leg IK | Internal | True | False | (-0.4, 0.2, 0) | (-0.4, 1e-07, 0) | 1e-07 | 0.2 | QUATERNION | COPY_ROTATION[Right Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Right Leg Footroll Front Back1 | Right Leg Footroll Front Back2 | Internal | True | False | (-0, 0.2, 0) | (-0, 1e-07, 0) | 0 | 0.2 | QUATERNION | COPY_ROTATION[Right Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Right Leg Footroll Front | Right Leg Footroll Front Back1 | Internal | True | False | (-0.2, -0.2, 0) | (-0.2, -1e-07, 0) | -0 | 0.2 | QUATERNION | COPY_ROTATION[Right Leg Footroll; inf=1]<br>LIMIT_ROTATION[; inf=1] |
| Right Leg Inner IK | Right Leg Footroll Front | Internal | True | False | (-0.2, -0, 0.2) | (-0.2, -0, -1e-07) | -1.5708 | 0.2 | QUATERNION | — |
| Right Leg IK Pole | Right Leg IK | Right Leg IK | True | False | (-0.2, -0.7, 0.4) | (-0.2, -0.9, 0.4) | 3.14159 | 0.2 | QUATERNION | — |
| Right Leg IK Pole Internal | Right Leg IK Pole | Internal | True | False | (-0.2, -0.7, 0.4) | (-0.2, -0.9, 0.4) | -3.14159 | 0.2 | QUATERNION | COPY_ROTATION[Right Leg IK Pole Line; inf=1] |
| Right Leg Footroll | Right Leg IK | Right Leg IK | True | False | (-0.2, 0.15, 0.05) | (-0.2, 0.35, 0.05) | 0 | 0.2 | QUATERNION | — |
| Right Arm IK | — | Right Arm IK | True | False | (-1.6, 0, 2.2) | (-1.9, 0, 2.2) | 0 | 0.3 | QUATERNION | CHILD_OF[Root; inf=1]<br>CHILD_OF[Waist; inf=0]<br>CHILD_OF[Body Top Bend; inf=0]<br>CHILD_OF[Right Shoulder; inf=0]<br>CHILD_OF[root_scale; inf=0] |
| Right Arm IK Inner | Right Arm IK | Internal | True | False | (-1.4, 0, 2.2) | (-1.6, 0, 2.2) | 0 | 0.2 | QUATERNION | — |
| Right Arm IK Pole | Right Arm IK | Right Arm IK | True | False | (-1, 0.8, 2.2) | (-1, 1, 2.2) | 0 | 0.2 | QUATERNION | — |
| Right Arm IK Pole Internal | Right Arm IK Pole | Internal | True | False | (-1, 0.8, 2.2) | (-1, 1, 2.2) | 0 | 0.2 | QUATERNION | COPY_ROTATION[Right Arm IK Pole Line; inf=1] |
| Left Arm IK | — | Left Arm IK | True | False | (1.6, 0, 2.2) | (1.9, 0, 2.2) | 0 | 0.3 | QUATERNION | CHILD_OF[Root; inf=1]<br>CHILD_OF[Waist; inf=0]<br>CHILD_OF[Body Top Bend; inf=0]<br>CHILD_OF[Left Shoulder; inf=0]<br>CHILD_OF[root_scale; inf=0] |
| Left Arm IK Pole | Left Arm IK | Left Arm IK | True | False | (1, 0.8, 2.2) | (1, 1, 2.2) | 0 | 0.2 | QUATERNION | — |
| Left Arm IK Pole Internal | Left Arm IK Pole | Internal | True | False | (1, 0.8, 2.2) | (1, 1, 2.2) | 0 | 0.2 | QUATERNION | COPY_ROTATION[Left Arm IK Pole Line; inf=1] |
| Left Arm IK Inner | Left Arm IK | Internal | True | False | (1.4, 0, 2.2) | (1.6, 0, 2.2) | 0 | 0.2 | QUATERNION | — |

## Full transform record

For every bone above, [rig_analysis.json](rig_analysis.json) records the exact `matrix_local`, pose initial transform and matrix, location/rotation/scale locks, inherit-scale mode, inherit-rotation flag, custom-shape and custom-shape transform, constraints including owner/target space and limit fields, and parent/child links.

