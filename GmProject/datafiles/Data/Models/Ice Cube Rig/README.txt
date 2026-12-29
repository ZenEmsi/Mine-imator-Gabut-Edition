Ice Cube Rig (Blender add-on 2.1.1)

Original author/maintainer: DarthLilo
License declared by the add-on: GPL-3.0-or-later
Source asset: Ice Cube Rig / Assets / ice_cube.blend

This built-in Mine-imator model contains the converted Ice Cube bone hierarchy,
rigid per-bone mesh shapes, and compatible copy-location, copy-rotation, and
copy-scale links. The converted rig can be posed and keyframed in Mine-imator's
timeline.

The timeline includes Ice Cube Controls with an Overall height and size parent,
then Body width, Head and face, Arms and hands, and Legs and feet groups. Select
one of these parts and edit its scale in the timeline to adjust it. For example,
change Z scale on Overall height and size to make the character taller or
shorter, and X scale on Body width to make the body slimmer or wider. The
individual facial bones are available in the Head and face timeline hierarchy
for posing.

The original Blender sidebar panels, their custom property sliders, driver
network, IK/FK switching and snapping, and weighted skin deformation are not yet
ported. Meshes with multiple bone influences use the strongest bone in this
conversion. These controls need Mine-imator-specific implementations before the
rig can match every Blender panel feature.
