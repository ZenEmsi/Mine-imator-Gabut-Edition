# Ice Cube IK/FK analysis

## Mode values and UI

Each side has a float mode property in [0,1]. For both arms and legs, **0 = FK and 1 = IK**. The standard asset defaults arms to FK and legs to IK. Each side is independent; collections change visibility when the mode changes. The float is a real continuous blend: each upper/lower deform bone has paired Copy Transforms constraints weighted `1 - side_ik` and `side_ik`. At intermediate values Blender blends the two source chains. Stretch and wrist/ankle-lock are separate 0–1 properties. The arm/leg solver uses native Blender IK constraints; the upper chain has a pole target, source pole angle, two-link arm/leg chain, and target/end controls. Arm IK roots also have Child Of constraints for root, waist, body bend and shoulder parent spaces, driven by enum properties.

## Conversion source behavior

In `Operators/ik_snapping.py`, `SNAP_IK_TO_FK` copies the matrix from its target bone to the IK control, then copies the pole-target matrix to the pole control. The operator IDs that do this are `arm_[l/r]_ik_to_fk` and `leg_[l/r]_ik_to_fk`; despite the `_to_fk` suffix they set the property to 1 and label the UI “Convert to IK”. The opposite IDs `*_fk_to_ik` label “Convert to FK”, copy evaluated IK upper/lower matrices into FK upper/lower, optionally copy the IK end control when the wrist/ankle lock is enabled, set the mode to 0 and swap visible collections. The source comments inside these paths describe “IK bones to FK” and “FK bones to IK” inconsistently with the visible labels/property values. Use the actual target assignment and property value as the contract.

When `ik_fk_keyframe` is enabled, the operator inserts transform keys and a mode-property key at the preceding frame and current frame. The implementation uses the current frame, and the key group differs slightly across the four converters.

## Direct behavioral test

The add-on was registered in a background Blender 4.5.17 process and all eight side/limb conversion operators returned `FINISHED`. For each limb, the source asset was reloaded, FK upper/lower controls were given a fixed non-rest rotation before FK→IK; in the reverse direction IK target and pole were translated before IK→FK. Evaluated matrices for bones marked deform were compared before/after. They did **not** match exactly in these deliberately perturbed tests: arm FK→IK maximum component delta 1.258 (90 bones changed on left; 90 right); arm IK→FK 0.1775 (12 left; 13 right); leg FK→IK 0.2922 left and 0.3887 right (38 each); leg IK→FK 0.1500 (23 left; 22 right). These are matrix-component differences, not normalized vertex distances. The test cases and raw summary are [conversion_tests.json](conversion_tests.json). The source blend formula is confirmed by the driver expressions in `rig_analysis.json`.

This result means the source snap operation is not yet proven to preserve arbitrary evaluated poses, and the tested cases indicate residual differences. The probe used manually edited controls on a freshly loaded sample; it did not establish whether a keyed production workflow has additional preconditions. The original conversion must be treated as a tested behavior with a mismatch, not as a pose-preserving guarantee.

## Port requirements

A faithful Mine-imator implementation needs four independent two-segment solvers, per-side FK chains, source pole angles, source end-control orientation, stretch/lock, parent-space selection and matching mode/collection behavior. A discrete IK/FK switch is not a continuous blend. To claim pose-preserving conversion, compare deform-bone transforms and sampled mesh vertices at the same frame before and after each direction, with both locks and parent-space options tested; fix the conversion math rather than hiding the difference with offsets.


