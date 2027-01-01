# Blender pose evaluation

Rig timelines store the column-major parent-relative rest matrix in rig_rest. A root stores the armature object's world matrix. Bone head, tail, length, connection, roll and inheritance metadata come from Blender's rest bones. One Blender unit maps to 16 editor units.

The normal timeline evaluator composes the rest frame, animated translation, rotation and scale. The C++ Matrix operator uses application order. In conventional column-vector notation, the default world transform is parentWorld × relativeRest × T × R × S. Bone orientation comes from the rest matrix, including roll. The pose basis is rebuilt from keyframe channels on each change. The stored rest matrix is never edited. Mine-imator rotation channels use degrees and correspond to Blender YXZ Euler order with opposite signs. Local and global rotation handles use the existing parent-frame conjugation and nearest Euler solution. Scale handles edit local scale. A global non-uniform scale that would introduce independent shear cannot be represented by the timeline's three scale channels.

rig_flags stores connected (1), parent-space location (2), disabled rotation inheritance (4), NONE (8), AVERAGE (16), NONE_LEGACY (32), FIX_SHEAR (64) and ALIGNED (128). FULL has no scale flag. For disabled rotation inheritance, rig_arm_rest stores the bone's rest matrix in armature space. Head placement uses the full parent transform independently of scale compensation. Connected bones ignore translation keys. Import again to obtain flags missing from earlier projects.

## Exported size and skinning

Ice Cube rigs only export the bones that deform a mesh, draw a handle, feed an exported control or are a parent of such a bone. Other armatures keep every bone. Materials shared between meshes export one texture.

rig_skin and rig_metadata are base64 text. Data starting with MIZ1 is followed by a qCompress block, anything else is the uncompressed data of earlier projects. Editors older than this format cannot open projects that contain it.

BlenderSkin.hpp merges equal triangle corners when a rig is loaded. Each material remembers the bones, spine sections, facial shapes and styles it depends on and is only rebuilt when one of them changes relative to the rig. Moving the rig as a whole rebuilds nothing.

## Reproducible comparison

Run from a Visual Studio developer prompt with Blender on PATH. On other platforms use a C++17 compiler named c++.

    blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tests/BlenderPose.py -- reference.json

The test compiles the engine Matrix methods, matrix_build and BlenderPose.hpp without the UI. It reads the exported hierarchy and MIR1 weights, evaluates the same poses in Blender and native C++, and compares world matrices, endpoints, normalized axes and linearly skinned vertices. The optional output records reference poses and channels. Matrix translations use editor pixels. Endpoint and vertex errors use Blender units. Threshold for each metric is 0.0002. Each input row contains parent index, flags, 16 rest entries, 16 armature-rest entries and nine channels (translation, degrees, scale). The first row is the object.

## Limits

The test exercises native matrix code separately from UI gestures, timeline interpolation, project file round trips and GPU rendering. It covers positive, nonzero scales. Reflected frames, singular transforms, combined disabled rotation with shear correction and pose constraints can differ. Local gizmos use a rotation frame without scale. Under shear that frame cannot align with all three nonorthogonal deformed directions simultaneously. Existing global rotation and Euler keyframe interpolation remain subject to those limitations.

Arbitrary Blender drivers, actions, constraints, dual-quaternion skinning, corrective shape keys and procedural shaders are not evaluated in the editor. Ice Cube uses separate native approximations of its IK chains, 32-segment torso, cage weights and facial expressions. The matrix comparison does not establish numerical parity for those approximations.
