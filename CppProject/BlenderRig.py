"""Executed only by Blender in background mode."""
import bpy
import json
import sys
import struct
import uuid
from pathlib import Path
from mathutils import Matrix


def convert(matrix):
    # Both spaces are Z-up. Convert translations to Mine-imator pixels.
    result = matrix.copy()
    result.translation *= 16
    return result


def flat(matrix):
    return [v for column in matrix.transposed() for v in column]


def uid():
    return uuid.uuid4().hex[:16].upper()


def timeline(name, parent, index, template, rest):
    return dict(id=uid(), name=name, parent=parent, parent_tree_index=index,
                type="cube", temp=template, has_temp=True, animated=True,
                tree_extend=True, scale_resize=False, default_values={}, keyframes={"0": {}},
                inherit=dict(position=True, rotation=True, scale=True, rot_point=False),
                rig_rest=json.dumps(flat(convert(rest)), allow_nan=False))


def cages(obj, arm):
    for mod in obj.modifiers:
        if mod.type == "LATTICE" and mod.object and mod.show_viewport:
            lat = mod.object
            if any(m.type == "ARMATURE" and m.object == arm for m in lat.modifiers):
                yield lat


def cage_sampler(obj, lat, indices):
    """Project cage weights onto mesh vertices in undeformed lattice space."""
    from itertools import product
    from math import floor
    grid = lat.data
    dims = grid.points_u, grid.points_v, grid.points_w
    modes = grid.interpolation_type_u, grid.interpolation_type_v, grid.interpolation_type_w
    start, end = grid.points[0].co.copy(), grid.points[-1].co.copy()
    transform = lat.matrix_world.inverted() @ obj.matrix_world
    groups = {g.index: indices[g.name] for g in lat.vertex_groups if g.name in indices}
    table = []
    for point in grid.points:
        entries = [(groups[g.group], g.weight) for g in point.groups if g.group in groups and g.weight > 0]
        total = sum(w for _, w in entries)
        table.append([(i, w/total) for i,w in entries])

    def axis(x, n, mode):
        i = floor(x)
        t = x-i
        if mode == 'KEY_BSPLINE':
            coeff = [(1-t)**3/6, (4-6*t*t+3*t**3)/6, (1+3*t+3*t*t-3*t**3)/6, t**3/6]
            i -= 1
        else:
            coeff = [1-t, t]
        return [(max(0,min(n-1,i+j)), w) for j,w in enumerate(coeff) if w>0]

    def sample(co):
        p = transform @ co
        coords = [(p[k]-start[k])*(dims[k]-1)/(end[k]-start[k]) if end[k]!=start[k] else 0 for k in range(3)]
        result = {}
        for (x,a),(y,b),(z,c) in product(*(axis(*v) for v in zip(coords,dims,modes))):
            for i,w in table[x+dims[0]*(y+dims[1]*z)]:
                result[i] = result.get(i,0) + a*b*c*w
        return list(result.items())
    return sample


def associated_meshes(scene, arm, warnings):
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in scene.objects:
        if obj.type != "MESH" or obj.hide_render or not obj.visible_get():
            continue
        direct = obj.find_armature()
        rigid = obj.parent == arm and obj.parent_type == "BONE"
        if direct != arm and not rigid and (direct or not any(cages(obj,arm))):
            continue
        # A disabled mask can collapse an entire accessory. Geometry nodes
        # may instead return instances, for which we keep the source surface.
        if not any(m.type == "NODES" for m in obj.modifiers) and not obj.evaluated_get(graph).data.polygons:
            warnings.add("Empty evaluated meshes were skipped.")
            continue
        yield obj


def diffuse_image(obj):
    for slot in obj.material_slots:
        mat = slot.material
        if mat and mat.use_nodes:
            for node in mat.node_tree.nodes:
                if node.type == "TEX_IMAGE" and node.image and node.image.has_data:
                    return node.image
                if node.type == "TEX_IMAGE" and node.image and node.image.size[0]:
                    return node.image
    return None


def save_skin(image, path):
    if image.packed_file and image.packed_file.data.startswith(b"\x89PNG"):
        path.write_bytes(image.packed_file.data)
    else:
        scene = bpy.context.scene
        scene.view_settings.view_transform = "Standard"
        scene.render.image_settings.file_format = "PNG"
        scene.render.image_settings.color_mode = "RGBA"
        image.save_render(str(path), scene=scene)



PANEL = ("Face Panel", "Left Eye Blink", "Right Eye Blink", "Mouth Control",
         "Teeth Upper M", "Teeth Lower M", "Tongue Bendy Tail")
BANDS = ("Teeth Upper", "Teeth Lower", "Tongue Bendy")


def face_sources(arm, objects):
    """Recognize Ice Cube with hidden driver-controlled facial surfaces."""
    if not arm.get("face_rig") or not any(o.name == "Head Faceless" for o in objects):
        return {}
    names = ["Mouth", "Mouth Left", "Mouth Right", "Mouth Upper", "Mouth Lower"]
    names += [side + part for side in ("Left ", "Right ")
              for part in ("Eye", "Eye Upper", "Eye Lower", "Iris", "Eyebrow")]
    sources = {name: bpy.context.scene.objects.get(name) for name in ("Eyewhites", "Eyes", "Eyebrows")}
    if all(n in arm.data.bones for n in names) and all(
            o and o.type == "MESH" and o.find_armature() == arm and o not in objects
            for o in sources.values()):
        return sources
    return {}


def face_atlas(image):
    # Blender pixel rows start at the bottom. Keep the original skin at the top.
    width, height = image.size
    colors = [(0.96, 0.96, 1, 1), (0.04, 0.022, 0.012, 1),
              (0.025, 0.009, 0.004, 1), (0.065, 0.008, 0.012, 1),
              (.87, .84, .78, 1), (.55, .065, .095, 1)]
    atlas = bpy.data.images.new("Facial materials", width, height + 8, alpha=True, float_buffer=True)
    row = [c for x in range(width) for c in colors[x*len(colors)//width]]
    atlas.pixels[:] = row * 8 + list(image.pixels[:])
    return atlas


def face_meshes(arm, sources, stream, used, height):
    bones = arm.data.bones
    ids = {b.name: i for i,b in enumerate(bones)}

    def vertex(point, control, color):
        weights = [(control, 1)] if isinstance(control, str) else control
        weights = [(ids[n], w) for n,w in weights if w > 0]
        stream.write(struct.pack("<8fI", *(point*16), 0, -1, 0,
                                 (color+.5)/6, 1-4/height, len(weights)))
        for i,w in weights:
            used.add(i)
            stream.write(struct.pack("<If", i, w))

    def info(name, count):
        return dict(name=name, transform=flat(Matrix.Identity(4)), materials=[dict(name=name, images=[])],
                    triangles=count, material_indices=[0]*count)

    # Hidden objects can have stale world matrices with auto-execution disabled.
    # Use the local mesh offsets and the corresponding rest controls instead.
    for color, (name, obj) in enumerate(sources.items()):
        mesh = obj.data
        mesh.calc_loop_triangles()
        origin = bones["Head"].head_local.copy()
        origin.z = bones["Left Eye"].head_local.z + (.1 if name == "Eyebrows" else .05 if name == "Eyewhites" else 0)
        for tri in mesh.loop_triangles:
            for j in tri.vertices:
                v = mesh.vertices[j]
                side = "Left " if v.co.x > 0 else "Right "
                control = side + ("Eye" if color == 0 else "Iris" if color == 1 else "Eyebrow")
                pos = origin + v.co
                pos.y = bones[side+"Eye"].head_local.y - .003*(color+1)
                if color == 2:
                    pos.y += v.co.y
                vertex(pos, control, color)
        yield info(name, len(mesh.loop_triangles))

    # Blend the lip curves toward each corner. All rows meet at the ends,
    # so the teeth and tongue stay inside the opening when it changes width.
    panel = all(n in ids for n in PANEL + BANDS)
    rows = ["Mouth Lower", "Teeth Lower", "Tongue Bendy", "Teeth Upper", "Mouth Upper"]
    if not panel:
        rows = [rows[0], rows[-1]]
    for k, color in enumerate([4,5,3,4] if panel else [3]):
        for segment in range(-8,8):
            for dx, dz in ((0,0),(1,0),(1,1),(0,0),(1,1),(0,1)):
                t = (segment+dx)/8
                corner = "Mouth Left" if t>0 else "Mouth Right"
                center = bones["Mouth"].head_local
                point = center.lerp(bones[corner].head_local, abs(t))
                point.y -= .005
                edge = t*t
                row = rows[k+dz]
                point.z += (.009 if row in ("Mouth Upper","Teeth Upper") else -.009)*(1-edge)
                vertex(point, [(corner,edge),(row,1-edge)], color)
        yield info(("Lower teeth","Tongue","Mouth opening","Upper teeth")[k] if panel else "Mouth opening",32)


def mesh_data(obj, arm, indices, stream, keep_materials, textures, used, vscale=1):
    mesh = obj.data
    mesh.calc_loop_triangles()
    if hasattr(mesh, "calc_normals_split"):
        mesh.calc_normals_split()
    relative = arm.matrix_world.inverted() @ obj.matrix_world
    normals = relative.to_3x3().inverted().transposed()
    groups = {g.index: indices[g.name] for g in obj.vertex_groups if g.name in indices}
    uv = mesh.uv_layers.active
    materials = []
    for slot in (obj.material_slots if keep_materials else []):
        mat = slot.material
        images = [bpy.path.abspath(n.image.filepath) for n in mat.node_tree.nodes
                  if n.type == "TEX_IMAGE" and n.image] if textures and mat and mat.use_nodes else []
        materials.append(dict(name=slot.name, images=images))
    samples = [cage_sampler(obj, lat, indices) for lat in cages(obj, arm)]
    rigid = indices.get(obj.parent_bone) if obj.parent == arm and obj.parent_type == "BONE" else None
    cache = {}
    for vertex in mesh.vertices:
        weights = [(groups[g.group],g.weight) for g in vertex.groups if g.group in groups and g.weight>0]
        if not weights and rigid is not None:
            weights = [(rigid,1)]
        for sample in samples:
            if not weights:
                weights = sample(vertex.co)
        cache[vertex.index] = weights
    faces = []
    for tri in mesh.loop_triangles:
        faces.append(tri.material_index)
        for i in tri.loops:
            loop = mesh.loops[i]
            vertex = mesh.vertices[loop.vertex_index]
            pos = (relative @ vertex.co) * 16
            normal = (normals @ loop.normal).normalized()
            u, v = uv.data[i].uv if uv else (0, 0)
            weights = cache[vertex.index]
            total = sum(w for _, w in weights)
            stream.write(struct.pack("<8fI", *pos, *normal, u, (1-v)*vscale, len(weights)))
            for bone, weight in weights:
                used.add(bone)
                stream.write(struct.pack("<If", bone, weight/total))
    return dict(name=obj.name, transform=flat(convert(relative)), materials=materials,
                triangles=len(faces), material_indices=faces)


def wire_control(pose):
    """Store the controller mesh as pairs of bone-local endpoints."""
    shape = pose.custom_shape
    if not shape or shape.type != "MESH" or len(shape.data.edges) > 1024:
        return []
    size = pose.bone.length if pose.use_custom_shape_bone_size else 1
    matrix = Matrix.LocRotScale(pose.custom_shape_translation * size,
                                pose.custom_shape_rotation_euler,
                                pose.custom_shape_scale_xyz * size)
    if pose.custom_shape_transform:
        matrix = pose.bone.matrix_local.inverted() @ pose.custom_shape_transform.bone.matrix_local @ matrix
    points = [tuple(round(v*16,5) for v in matrix @ vert.co) for vert in shape.data.vertices]
    return [v for edge in shape.data.edges for i in edge.vertices for v in points[i]]


def control_profile(arm, bones, tracks, used, has_face=False):
    index = {b.name:i for i,b in enumerate(bones)}
    chains = []
    visible = set()
    facial = []
    panel = has_face and all(n in index for n in PANEL + BANDS)
    # Recognize the Ice Cube constraint layout, independent of object names.
    # Other armatures retain their original vertex groups and rest transforms.
    for p in arm.pose.bones:
        if not p.name.endswith(" Upper Deform"):
            continue
        prefix = p.name[:-len(" Upper Deform")]
        key = prefix.lower().replace(" ", "_") + "_ik"
        if key not in arm:
            continue
        names = [prefix + suffix for suffix in (" Upper FK"," Lower FK"," IK"," IK Pole")]
        names.append(next((prefix+s for s in (" Wrist Control"," Ankle Control") if prefix+s in index), ""))
        names.append(prefix+" Twist")
        if not all(n in index for n in names) or "Root" not in index:
            continue
        upper, lower, target, pole, end, twist = [index[n] for n in names]
        if not bones[upper].parent or bones[lower].parent != bones[upper]:
            continue
        spline = [i for i,b in enumerate(bones) if i in used and
                  (b.name == prefix+" Spline" or b.name.startswith(prefix+" Spline."))]
        if not spline:
            continue
        base = index[bones[upper].parent.name]
        roll = index.get(prefix+" Footroll", -1)
        tracks[target]["rig_solver"] = 0
        chains.append(dict(tip=index.get(prefix+" Tweak 6",-1), upper=upper, lower=lower, target=target, pole=pole, end=end,
                           twist=twist, base=base, root=index["Root"], roll=roll,
                           ik=bool(arm[key]), spline=spline))
        visible.update([upper,lower,target,pole,end,twist,roll])
    for i,b in enumerate(bones):
        pose = arm.pose.bones[b.name]
        show = not b.hide and (not b.collections or any(c.is_visible_effectively for c in b.collections))
        if chains:
            face = has_face and (b.name in {"Mouth", "Mouth Upper", "Mouth Lower", "Mouth Left", "Mouth Right"}
                    or b.name in {side+part for side in ("Left ", "Right ") for part in ("Eye", "Iris", "Eyebrow")})
            face = face or (panel and b.name in PANEL)
            if face:
                facial.append(i)
            show = face or i in visible or b.name in {"Head","Root","Body","Body Top Bend","Waist",
                                              "Hip","Left Shoulder","Right Shoulder","Head Squish"}
        if show:
            points = wire_control(pose)
            if points:
                tracks[i]["rig_wire"] = points
                if chains:
                    # 1 move, 2 rotate. Add 2 for secondary handles.
                    rotate = b.name.endswith((" FK", " Twist", " Control", " Footroll", " Shoulder")) or b.name in {"Head","Waist","Hip"}
                    detail = b.name.endswith((" FK"," Twist"," Footroll"," Shoulder"," Wrist Control"," Ankle Control")) or b.name in {
                        "Head Squish","Waist","Teeth Upper M","Teeth Lower M","Tongue Bendy Tail",
                        "Left Eye","Right Eye","Mouth Upper","Mouth Lower","Mouth Left","Mouth Right"}
                    tracks[i]["rig_tool"] = (2 if rotate and b.name != "Mouth Control" else 1) + 2*detail
                tracks[i]["rig_color"] = (0xff9944 if b.name.startswith("Left ") else
                                          0x5050ff if b.name.startswith("Right ") else 0x55dc86)
        if chains or used:
            tracks[i]["rig_control"] = not ("rig_wire" in tracks[i] or (not chains and i in used))
        if chains and tracks[i]["rig_control"] and b.name != "root_scale":
            tracks[i]["rig_helper"] = True
    drivers = {}
    if panel and chains:
        drivers = {bones[i].name:i for i in facial}
        for name in BANDS:
            drivers[name] = index[name]
            facial.append(index[name])
    return dict(chains=chains, face=facial, drivers=drivers, head=index.get("Head",-1), squish=index.get("Head Squish",-1),
                chest=index.get("Body Top Bend",-1), torso=index.get("Body Bendy",-1))



def export(folder, meshes=True, materials=True, textures=True, hierarchy=True, transforms=True):
    scene = bpy.context.scene
    arms = [o for o in scene.objects if o.type == "ARMATURE" and o.data.bones]
    if not arms:
        raise ValueError("No armature with bones in the active scene")
    for arm in arms:
        arm.data.pose_position = "REST"
    bpy.context.view_layer.update()
    templates, resources = [], []
    tracks = []
    warnings = set()
    for number, arm in enumerate(arms):
        template = uid()
        used = set()
        skin = None
        root = timeline(arm.name, "root", number, template, arm.matrix_world if transforms else Matrix.Identity(4))
        if transforms and arm.matrix_world.to_3x3().determinant() < 0:
            warnings.add("Mirrored armature axes may reverse rotation handles.")
        root["rig_index"] = -1
        tracks.append(root)
        bones = list(arm.data.bones)
        ids = {b.name: uid() for b in bones}
        indices = {}
        metadata = []
        with (folder / f"{number}.bin").open("wb") as stream:
            stream.write(struct.pack("<4sI", b"MIR1", len(bones)))
            for i, b in enumerate(bones):
                rest = b.matrix_local
                local = b.parent.matrix_local.inverted() @ rest if hierarchy and b.parent else rest
                parent = ids[b.parent.name] if hierarchy and b.parent else root["id"]
                track = timeline(b.name, parent, -1, template, local)
                track.update(id=ids[b.name], rig_index=i, rig_length=b.length*16)
                if hierarchy:
                    mode = b.inherit_scale
                    modes = {"FULL":0, "NONE":8, "AVERAGE":16, "NONE_LEGACY":32, "FIX_SHEAR":64, "ALIGNED":128}
                    if b.parent and not b.use_inherit_rotation and mode in {"FIX_SHEAR", "ALIGNED"}:
                        warnings.add(f"Inherit Scale {mode} without inherited rotation is approximate under shear.")
                    if b.parent and mode not in modes:
                        warnings.add(f"Inherit Scale {mode} is approximated by FULL. Shear correction is unavailable.")
                    flags = int(b.use_connect and b.parent is not None) | (0 if b.use_local_location else 2)
                    if b.parent:
                        flags |= (0 if b.use_inherit_rotation else 4) | modes.get(mode,0)
                    if flags:
                        track["rig_flags"] = flags
                    if flags & 4:
                        track["rig_arm_rest"] = json.dumps(flat(convert(rest)), allow_nan=False)
                tracks.append(track)
                if b.use_deform:
                    indices[b.name] = i
                metadata.append(dict(name=b.name, head=list(b.head_local), tail=list(b.tail_local),
                                     roll=bpy.types.Bone.AxisRollFromMatrix(rest.to_3x3())[1],
                                     inherit_scale=b.inherit_scale, inherit_rotation=b.use_inherit_rotation,
                                     local_location=b.use_local_location, connected=b.use_connect, hidden=b.hide, deform=b.use_deform))
                stream.write(struct.pack("<16f", *flat(convert(rest).inverted())))
            associated = []
            sources = {}
            if meshes:
                objects = list(associated_meshes(scene, arm, warnings))
                sources = face_sources(arm, objects) if hierarchy and materials and textures else {}
                vscale = 1
                if sources:
                    skin = next((im for o in objects if (im := diffuse_image(o))), None)
                    if skin:
                        vscale = skin.size[1]/(skin.size[1]+8)
                for obj in objects:
                    if any(cages(obj,arm)):
                        warnings.add("Lattice weights are projected to bones. Spline constraints and corrective cages are approximated.")
                    image = diffuse_image(obj) if materials and textures else None
                    if image:
                        if skin and skin != image:
                            warnings.add("Only one diffuse texture per armature is supported.")
                        else:
                            skin = image
                    if any(m.type != "ARMATURE" or m.use_deform_preserve_volume or
                           m.use_bone_envelopes or m.vertex_group for m in obj.modifiers):
                        warnings.add("Modifiers, masks, envelopes and preserve volume are not evaluated.")
                    if obj.data.shape_keys:
                        warnings.add("Only base geometry is imported for shape keys.")
                    associated.append(mesh_data(obj, arm, indices, stream, materials, textures, used, vscale))
                    if obj.material_slots and not image:
                        warnings.add("Procedural materials use native shape shading.")
                if sources and skin:
                    skin = face_atlas(skin)
                    associated.extend(face_meshes(arm, sources, stream, used, skin.size[1]))
                    warnings.add("Ice Cube uses native eye and brow meshes with simplified colors and mouth controls.")
            if arm.animation_data or any(p.constraints for p in arm.pose.bones):
                warnings.add("Actions and constraints are omitted. Bones start at rest.")
            profile = control_profile(arm, bones, tracks[-len(bones):], used, bool(sources and skin)) if hierarchy else {}
            root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, meshes=associated, controls=profile),
                                              ensure_ascii=False, allow_nan=False)
        tex = "null"
        if skin:
            tex = uid()
            filename = "rig_" + tex + ".png"
            save_skin(skin, folder / filename)
            resources.append(dict(id=tex,type="texture",filename=filename))
        templates.append(dict(id=template, type="cube", name=arm.name, shape=dict(
            tex=tex, tex_material="null", tex_normal="null", closed=True,
            tex_hrepeat=1, tex_vrepeat=1, detail=32)))
    package = dict(format=38, rig_version=1, timelines=tracks, warnings=sorted(warnings),
                   templates=templates, resources=resources)
    (folder / "rig.json").write_text(json.dumps(package, ensure_ascii=False, allow_nan=False), "utf8")


if __name__ == "__main__":
    folder, mode = sys.argv[sys.argv.index("--")+1:]
    try:
        export(Path(folder), *(flag == "1" for flag in mode.split(",")))
    except Exception as exc:
        Path(folder, "error.txt").write_text(str(exc), "utf8")
        raise
