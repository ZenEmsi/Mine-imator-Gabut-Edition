# Blender pose evaluation

Rig timelines store the column-major parent-relative rest matrix in rig_rest. A root stores the armature object's world matrix. Bone head, tail, length, connection, roll and inheritance metadata come from Blender's rest bones. One Blender unit maps to 16 editor units.

The normal timeline evaluator composes the rest frame, animated translation, rotation and scale. The C++ Matrix operator uses application order. In conventional column-vector notation, the default world transform is parentWorld × relativeRest × T × R × S. Bone orientation comes from the rest matrix, including roll. The pose basis is rebuilt from keyframe channels on each change. The stored rest matrix is never edited. Mine-imator rotation channels use degrees and correspond to Blender YXZ Euler order with opposite signs. Local and global rotation handles use the existing parent-frame conjugation and nearest Euler solution. Scale handles edit local scale. A global non-uniform scale that would introduce independent shear cannot be represented by the timeline's three scale channels.

rig_flags stores connected (1), parent-space location (2), disabled rotation inheritance (4), NONE (8), AVERAGE (16), NONE_LEGACY (32), FIX_SHEAR (64) and ALIGNED (128). FULL has no scale flag. For disabled rotation inheritance, rig_arm_rest stores the bone's rest matrix in armature space. Head placement uses the full parent transform independently of scale compensation. Connected bones ignore translation keys. Import again to obtain flags missing from earlier projects.

## Exported size and skinning

Ice Cube rigs only export the bones that deform a mesh, draw a handle, feed an exported control or are a parent of such a bone. Only bones with a handle become tracks. The others follow them in rig.json and the mesh data, counted by controls.inner, and the editor keeps them in place below their parent. Other armatures keep every bone. Materials shared between meshes export one texture.

rig_skin and rig_metadata are base64 text. Data starting with MIZ1 is followed by a qCompress block, anything else is the uncompressed data of earlier projects. Editors older than this format cannot open projects that contain it.

BlenderSkin.hpp merges equal triangle corners when a rig is loaded. Each material remembers the bones, spine sections, facial shapes and styles it depends on and is only rebuilt when one of them changes relative to the rig. Moving the rig as a whole rebuilds nothing.

## Extruded skin pixels

Ice Cube has two meshes parked above its head, Head Extrude and Hat Layer Extrude, with one square per skin pixel. BlenderExtrude.hpp uses them to let pixels of the head or hat stand out as boxes that follow the head. Projects store them as rig_extrude on the rig, "number:depth" pairs with number layer*512+row*32+column of the head part of the skin and the depth in skin pixels. Earlier imports work too.

Neighbouring pixels share their edges, also across two or three sides of the head, so hair drawn around the head is one closed shell. Different depths meet with a step.

A pixel can belong to a part, "number:depth:part", such as a lock of hair. "b<part>:angle:edge" rolls the part outwards along an arc that starts at the edge it stays attached at (0 top, 1 bottom, 2 left, 3 right) and reaches the angle at its other end. Parts are not keyframed.

BlenderExtrude::sheets turns the parts of a layer into a grid with four places per pixel. Pixels next to each other hand over between their centers, and the sides of the head follow each other near their common edge, so extruded pixels stay connected however they bend. Flat pixels are not pulled along. Hat pixels that leave the head are hidden on the head itself. The boxes are only made again when the pixels or body settings change.

blender_buffer returns the boxes for the material of such a mesh, and the copy above the head for -1 minus that material. The copy is only drawn in views with their overlays on, never in exports or shadows.

## Control lines

An Ice Cube rig has about 2700 control lines. blender_wire projects and draws all lines of a control at once. BlenderWire.hpp keeps them between redraws. Changing culling or other render state between lines submits every line on its own, which costs far more than the lines themselves.

## Ice Cube properties

Ice Cube rigs have tracks with rig_mode_role 4 after their bones, whose horizontal position is a value. One per limb blends it from FK (0) to IK (1) and refers to the IK target with rig_mode_target, the others are the settings of the Ice Cube panel. rig_metadata lists them in controls.properties with the names of their choices. The influence tracks start with the instant transition, so a limb changes at its keyframe. Earlier projects have no such tracks and keep the mode stored in rig_solver.

Every setting of the rig's own panel takes effect in the editor, nothing has to be imported again. SETTINGS in BlenderRig.py lists them. The importer switches the rig to a neutral state, shows everything the settings switch between at once and records it:

- controls.parts holds ranges of mesh corners that only exist with some settings, such as the arms of every type or the faces a mask removes. Each condition is a property, a kind and an operand: a mask of allowed values (0), a bit that has to be set (1) or a value that has to be exceeded (2). handles_when has the same conditions for handles.
- A recorded face shape can have a gain, a list of a property with the values for nothing and for all of it. What a setting does to a control of the face is one more grid with the difference, so jaw strength, round jaw and jaw shape multiply while the others add up.
- shapes move vertices by a setting, relative to the value in base that the mesh was exported with.
- constraints, shifts of the arms, folds and spine_ease are recorded for every arm type or for both ends of bend smoothness and body bend shape. sizes has the scale of the rig with and without Minecraft proportions.

Settings show up in the timeline once they have a second keyframe. Rigs imported before these settings existed only show the ones they have, they need to be imported again for the rest.

blender_limb and blender_limb_pose give the controls of the other system and the channels that put them where the limb is, which action_rig_limb uses to switch a limb without moving it. A stretched leg with a turned foot, or a knee bent sideways, cannot be expressed by the other system exactly.

- controls.shapes holds how much one unit of a body setting, or a fully stretched head or torso, moves mesh corners before skinning.
- controls.anchors holds where every bone grips a point inside a lattice. Blender moves the lattice points, not the mesh, so each bone turns the point around a place of its own.
- fold in every chain holds the places of the spline bones and the strength of the crease correction for angles of the elbow or knee, relative to a plain hinge.

## Rigs with their own controls

Every armature that is not an Ice Cube rig is exported with what moves it and evaluated again in the editor. Armatures that only help an Ice Cube rig are left out.

- BlenderGraph.py describes bones, constraints, IK, drivers, custom properties, bendy bones and control visibility. BlenderGraph.hpp evaluates them in armature space and Blender units.
- BlenderMesh.py stores each mesh before its first armature or lattice, followed by the steps after it: armature, lattice, blend (modifiers that average points, such as subdivision) and attach (modifiers such as bevel, bound to the surface). BlenderMesh.hpp runs the steps and only rebuilds meshes that changed.
- BlenderMaterial.py writes one texture per material by following its base colour. Images are copied unchanged when nothing alters them.

These rigs use MIR3 data: magic, number of bones and properties, number of arrays, then per array its kind (0 float, 1 integer), length and values. rig_metadata refers to the arrays by position. Editors without MIR3 cannot open projects that contain it.

A custom property is a track with rig_mode_role 4 below its bone or the rig. Its horizontal position is the value. The bones in the timeline hold the keyed pose without constraints. Handles, wires and objects attached to a bone use the evaluated pose.

Not evaluated: Spline IK, Shrinkwrap, Clamp To, Follow Path and bone envelopes. IK stiffness and the stretch of two-bone chains reach the same goal but may bend differently. Controls that target another armature stay where that armature was saved. The importer warns about these.

Compare any rig with Blender, from the exported files to the drawn vertices:

    blender -b --factory-startup rig.blend --python-exit-code 1 -P tests/BlenderSkin.py -- 20

## Reproducible comparison

Run from a Visual Studio developer prompt with Blender on PATH. On other platforms use a C++17 compiler named c++.

    blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tests/BlenderPose.py -- reference.json

The test compiles the engine Matrix methods, matrix_build and BlenderPose.hpp without the UI. It reads the exported hierarchy and MIR1 weights, evaluates the same poses in Blender and native C++, and compares world matrices, endpoints, normalized axes and linearly skinned vertices. The optional output records reference poses and channels. Matrix translations use editor pixels. Endpoint and vertex errors use Blender units. Threshold for each metric is 0.0002. Each input row contains parent index, flags, 16 rest entries, 16 armature-rest entries and nine channels (translation, degrees, scale). The first row is the object.

## Limits

The test exercises native matrix code separately from UI gestures, timeline interpolation, project file round trips and GPU rendering. It covers positive, nonzero scales. Reflected frames, singular transforms, combined disabled rotation with shear correction and pose constraints can differ. Local gizmos use a rotation frame without scale. Under shear that frame cannot align with all three nonorthogonal deformed directions simultaneously. Existing global rotation and Euler keyframe interpolation remain subject to those limitations.

Actions are not imported. Ice Cube uses separate native approximations of its IK chains, 32-segment torso, cage weights and facial expressions. The matrix comparison does not establish numerical parity for those approximations.
