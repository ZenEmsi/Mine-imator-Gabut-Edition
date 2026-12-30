# Ice Cube facial system

## Construction

The face is a group of native mesh objects, not one face texture switch or a set of shape keys. The standard asset includes `Head`, `Head Faceless`, `Eyewhites`, `Eyes`, `Eyebrows`, `Mouth Inside`, `Teeth` and `Tongue`, plus eyelashes/tear/blush/eyebag emotion geometry. The 434-bone armature includes a face panel, eye and iris controls, separate blink controls, eyebrow and mouth corners/upper/lower controls, round-mouth controls, teeth and tongue controls, plus hidden helpers. Bone constraints and drivers combine their motion with mesh visibility and lattices. The rig has 249 armature drivers; 303 additional object-level drivers control mesh modifiers, visibility and geometry. See [all_drivers.json](all_drivers.json).

The source add-on exposes face on/off, eye/mouth toggles, eye tracking, cartoon mouth, O-mouth mode, emotion switches, blink position, eye/mouth/inner-mouth depth, fluid face strength, jaw shape/strength, tears/blush, eyebrow height/taper, lipstick controls, teeth curve and tongue options. Their exact property bounds/defaults are in `Properties/floats.py` and `Properties/booleans.py`; the armature report records saved ID-property values.

## Observed dependencies

- Eye blink bones have limit/copy constraints whose influence is driven by `eye_toggle`. Eye upper/middle/lower bones receive transformations from eyelid controls and copy-transform constraints from blink-position helpers. Drivers use local Y from the blink control and the `emotion_eye_shape` property; some constraints also depend on `fluid_face_strength`.
- `Mouth Control` is constrained to a hidden helper with influence driven by `mouth_toggle`. Mouth corner and lip constraints switch between cartoon-mouth and round-mouth inputs. Upper/lower lips, inner mouth, teeth and tongue each have separate controls and linked driver behavior.
- The add-on's `cartoon_mouth` property demonstrably changed the tested `Mouth Left` constraint influence between the round/cartoon paths. The mouth and eye UI toggles were tested on the installed add-on and restored.
- Face source meshes may use masks, armature modifier, lattice modifiers, material/texture references and Geometry Nodes in addition to bone controls.

## Mine-imator status

The importer recognizes the Ice Cube face by its armature property and source meshes, packs the face images/material swatches into a texture atlas, imports face meshes and bone indices, and exports data-driven mappings for selected eye/blink/mouth controls. `BlenderControls` applies these mappings and includes a simplified mouth opening/teeth/tongue relationship. The exporter itself warns that Blender face drivers and constraints are approximated. It does not run arbitrary Blender drivers or copy/limit constraints. Facial parity, the full emotion matrix, simultaneous properties and every extreme value are therefore **not verified**. A schematic panel alone is not parity.

## Required validation

Use a source-control baseline for each face property; capture evaluated face-bone transforms and deformed mesh vertices at minimum/default/maximum, plus representative simultaneous pairs. Include both blink toggle and blink travel, eye tracking, cartoon/O-mouth, mouth opening and width, teeth/tongue, emotion switches and face disable. Compare textures/material assignment and visible geometry as well as control matrices.


