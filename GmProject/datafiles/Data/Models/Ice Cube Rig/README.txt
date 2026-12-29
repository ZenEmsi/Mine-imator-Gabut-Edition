Ice Cube Rig (Blender add-on 2.1.1)

Original author/maintainer: DarthLilo
License declared by the add-on: GPL-3.0-or-later

The original Blender project and add-on sources are bundled in
Source/Ice Cube Rig source.zip. The original ice_cube.blend is also included
here so Mine-imator can install it into a project as a built-in model.

Mine-imator reads the original .blend through Blender when a user imports an
arbitrary .blend file. The bundled Ice Cube Rig ships with a generated runtime
mesh cache, so installing this built-in model does not require Blender.

The cache keeps the Blender bone hierarchy and lets users animate those bones
as model parts. Blender's IK solvers, drivers, shape-key controls, and add-on
panels are not executed by Mine-imator yet. Mesh vertices are attached to
their strongest bone influence, so weighted deformation is approximated.
