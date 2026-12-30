# Feature compatibility matrix

“Implemented” is reserved for a feature that passes behavioral testing against the original. The current branch contains working native import/pose code but does not establish complete Ice Cube 2.1.1 parity.

| Original feature | Blender implementation | Mine-imator implementation | Status |
|---|---|---|---|
| Root control | Armature object transform and Root/control bones | Root timeline world matrix plus native child timelines | Partial; transform path covered by generic matrix tests, Ice Cube control behavior not fully compared |
| Additional source controllers | 256 non-hidden custom-shape controls in the original asset | All 256 export with wire geometry, source hierarchy, and editable timelines; advanced controls are in Controls: All | Partial; source/export inventory matches, native behavior sweep not run |
| Arm IK | Per-side IK chain, pole, target, 5 parent spaces, 0–1 stretch and wrist lock | Native two-segment solver, pole, parent selector, continuous stretch/lock inputs | Partial; C++ behavioral test added but unavailable without Qt build |
| Arm FK | Upper/lower FK chain and wrist control | Editable timeline bones | Partial; skeletal transform path exists, all source combinations not validated |
| Leg IK | Per-side two-link chain, pole, 4 parent spaces, foot roll, ankle lock and stretch | Native solver, foot roll, parent selector, continuous stretch/lock inputs | Partial; C++ behavioral test added but unavailable without Qt build |
| Leg FK | Upper/lower FK and ankle control | Editable timeline bones | Partial; complete source behavior not compared |
| IK/FK blending | 0–1 float blends FK and IK deform-copy constraints; visibility switches at mode endpoints; operators snap channels | Auto/FK/IK/Blend modes, 0–1 native matrix blend and keyframeable blend/mode channels | Partial; native test added, not run here; pose-preserving conversion remains missing |
| Parent-space switching | Child Of constraints driven by side enum, including inverse offsets | Source Child Of target bones, 4×4 inverse offsets, enum defaults, and keyframeable parent-space channel | Partial; native switch math has not been compared against matched Blender poses |
| Pole controls | Bone target and Blender IK pole target/pole angle | Geometric two-link solver with pole-angle field | Partial; all orientations and degeneracies not matched |
| Face visibility/toggles | Mesh/collection and constraint influence drivers | Original face meshes export; 44 transform constraint mappings are imported | Partial; emotion/visibility drivers and texture switches remain missing |
| Facial controls | Eye/blink/lip/round-mouth/teeth/tongue bones, constraints and drivers | Data-driven eye/blink/mouth subset and simple teeth/tongue relation | Partial; full driver graph and expression matrix missing |
| Facial deformation | Mesh/armature/lattice/material/visibility drivers | Face atlas and imported meshes plus bone skinning | Partial; source face geometry imported, visual/driver parity unverified |
| Body bend | B-Bone/spline IK and corrective lattices | 32-sample cubic spine approximation | Partial; not the original spline/lattice evaluation |
| Body/limb deformation | Per-property lattice cages, armature, Geometry Nodes and corrective stages | Lattice-to-bone weight projection, matrix skinning, selected squish | Partial; cages and modifiers approximated |
| Taper, bulge, width, hip, breast settings | Drivers plus multiple lattice cages | No complete property-to-cage evaluator | Missing |
| Fingers and variants | 3×3, 4×3, 4×4 arm/hand meshes, optional fingers, Steve/Alex/thin arms | Mesh import can read selected visible associated meshes | Partial; native variant controls not parity tested |
| Save/reopen imported rig | Blender source uses native `.blend`; project stores controls/mesh/skin snapshot | Native project timeline plus import snapshot and staged textures | Partial; structural code path exists, full animation round trip not verified here |
| Timeline evaluation | Blender action/driver/constraint graph | Native timeline transforms and deterministic dirty-pose skin buffer | Partial; generic transform tests pass, source actions/drivers are omitted |
| Animation compatibility | Animated controls, properties, IK/FK changes, facial drivers and deformation properties | Controller transforms and limb mode/blend/lock/stretch/parent use native keyframe channels; CppGen and channel packing checks pass | Partial; end-to-end playback, copy/duplicate, and save/reload not verified; facial/customization channels remain incomplete |
| Undo/redo | Blender undo operators | Import staging snapshot and packed texture restore | Partial; dedicated user-visible round trip not verified in this analysis |

## Evidence references

- Source and rig inventory: [ICE_CUBE_RIG_ARCHITECTURE.md](ICE_CUBE_RIG_ARCHITECTURE.md) and [ICE_CUBE_BONE_HIERARCHY.md](ICE_CUBE_BONE_HIERARCHY.md).
- Controller perturbations: [ICE_CUBE_CONTROLLER_BEHAVIOR.md](ICE_CUBE_CONTROLLER_BEHAVIOR.md).
- Conversion test results: [ICE_CUBE_IK_FK_ANALYSIS.md](ICE_CUBE_IK_FK_ANALYSIS.md).
- Face and deformation: [ICE_CUBE_FACIAL_SYSTEM.md](ICE_CUBE_FACIAL_SYSTEM.md), [ICE_CUBE_DEFORMATION_ANALYSIS.md](ICE_CUBE_DEFORMATION_ANALYSIS.md).
- Native import and matrix representation: [MINEIMATOR_PORTING_SPEC.md](MINEIMATOR_PORTING_SPEC.md).


