"""Run in Blender with --factory-startup --disable-autoexec --python-exit-code 1."""
import bpy
import json
import runpy
import struct
import tempfile
from pathlib import Path

export = runpy.run_path(str(Path(__file__).resolve().parents[1]/"CppProject/BlenderRig.py"))["export"]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.object.armature_add(enter_editmode=True)
arm = bpy.context.object
other = arm.data.edit_bones.new("second")
other.head, other.tail = (1,0,0), (1,0,1)
bpy.ops.object.mode_set(mode="OBJECT")
bpy.ops.object.add(type="LATTICE")
lat = bpy.context.object
lat.data.interpolation_type_u = 'KEY_LINEAR'
lat.modifiers.new("skin","ARMATURE").object = arm
for i,b in enumerate(arm.data.bones):
    lat.vertex_groups.new(name=b.name).add(list(range(i,8,2)),1,"REPLACE")
mesh = bpy.data.meshes.new("panel")
mesh.from_pydata([(-.5,0,0),(.5,0,0),(0,0,.25)],[],[(0,1,2)])
obj = bpy.data.objects.new("panel",mesh)
bpy.context.scene.collection.objects.link(obj)
obj.modifiers.new("cage","LATTICE").object=lat
hidden = obj.copy()
hidden.hide_render = True
bpy.context.scene.collection.objects.link(hidden)
material=bpy.data.materials.new("surface")
material.use_nodes=True
image=bpy.data.images.new("packed",width=4,height=4)
image.pack()
material.node_tree.nodes.new("ShaderNodeTexImage").image=image
mesh.materials.append(material)
with tempfile.TemporaryDirectory() as folder:
    path=Path(folder)
    export(path)
    doc=json.loads((path/"rig.json").read_text("utf8"))
    assert len(doc["resources"])==1
    resource=doc["resources"][0]
    assert resource["id"]==doc["templates"][0]["shape"]["tex"]
    assert (path/resource["filename"]).read_bytes().startswith(b"\x89PNG")
    with (path/"0.bin").open("rb") as f:
        f.seek(8+2*64)
        for _ in range(3):
            x,*_,count=struct.unpack("<8fI",f.read(36))
            weights=dict(struct.unpack("<If",f.read(8)) for _ in range(count))
            assert abs(weights.get(1,0) - (.5+x/16))<1e-5, (x,weights)
        assert not f.read()
    print("PASS lattice interpolation, packed texture and hidden variant")
