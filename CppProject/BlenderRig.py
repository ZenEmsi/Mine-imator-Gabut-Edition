"""Executed only by Blender in background mode."""
import bpy
import json
import sys
import struct
import tempfile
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
         "Round Mouth Left", "Round Mouth Right", "F_Emote",
         "Teeth Upper M", "Teeth Lower M", "Tongue Bendy Tail")
BANDS = ("Teeth Upper", "Teeth Lower", "Tongue Bendy")


def face_sources(arm):
    """Choose the active Ice Cube face meshes from the rig's visibility properties."""
    if not arm.get("face_rig") or bpy.context.scene.objects.get("Head Faceless") is None:
        return {}
    # The real Head object is an internal face driver centered at the armature
    # origin. Mine-imator uses Head Faceless as the shell and offsets the face
    # layers onto that shell. Blender's drivers hide these layers from render.
    names = ["Eyewhites", "Eyes"]
    if arm.get("eye_toggle", True):
        names.append("Eyebrows")
    if arm.get("mouth_toggle", True):
        # "Mouth Inside" in the source rig is a hidden 1.9-unit black sphere
        # used by Blender's face masking setup. Exporting it as a visible mesh
        # makes a black shell around the much smaller 0.8-unit Minecraft head.
        # Export only the actual mouth aperture and teeth surfaces.
        names.extend(("Mouth opening", "Teeth", "Upper teeth", "Lower teeth"))
        # Ice Cube 2.1.1 keeps the deformable mouth patch on the hidden
        # internal Head mesh. Head Faceless is only the rigid outer shell and
        # has no lip vertex weights, so export just Head triangles weighted to
        # the mouth bones as a separate, animated face layer.
        head = bpy.context.scene.objects.get("Head")
        if head and any(g.name.startswith(("Left Mouth", "Right Mouth", "Center Mouth", "Mouth Upper", "Mouth Lower"))
                        for g in head.vertex_groups):
            names.append("Head")
        if arm.get("tongue", False):
            names.append("Tongue")
    scene = bpy.context.scene
    sources = []
    for name in names:
        obj = scene.objects.get(name)
        if obj and obj.type == "MESH" and obj.find_armature() == arm:
            sources.append(obj)
    if any(obj.name in {"Head", "Mouth opening", "Teeth", "Upper teeth", "Lower teeth"} for obj in sources):
        return sources
    return {}


def material_image(mat):
    if mat and mat.use_nodes:
        for node in mat.node_tree.nodes:
            image = node.image if node.type == "TEX_IMAGE" else None
            if not image:
                continue
            if image.size[0] and image.has_data:
                return image
            # Blender can leave a packed FILE image without decoded pixel
            # data after opening another add-on's .blend. Re-load its packed
            # bytes from a temporary file instead of treating it as missing.
            packed = image.packed_file
            if packed and packed.size:
                path = None
                try:
                    with tempfile.NamedTemporaryFile(suffix=Path(image.filepath).suffix or ".png", delete=False) as handle:
                        path = Path(handle.name)
                        handle.write(packed.data)
                    loaded = bpy.data.images.load(str(path), check_existing=False)
                    node.image = loaded
                    return loaded
                except Exception:
                    pass
                finally:
                    if path:
                        path.unlink(missing_ok=True)
            # Add-on .blend files can retain absolute texture paths from the
            # author's machine. Resolve same-named bundled images beside the
            # project before reporting them missing.
            if image.source == "FILE" and bpy.data.filepath:
                candidate = Path(bpy.data.filepath).parent / Path(bpy.path.basename(image.filepath))
                if candidate.is_file():
                    try:
                        image = bpy.data.images.load(str(candidate), check_existing=False)
                        node.image = image
                    except Exception:
                        pass
                    if image.size[0] and image.has_data:
                        return image
    return None


def missing_material_image(mat):
    material_image(mat)
    if mat and mat.use_nodes:
        for node in mat.node_tree.nodes:
            image = node.image if node.type == "TEX_IMAGE" else None
            if image and image.source == "FILE" and (not image.has_data or not image.size[0]):
                return image
    return None


def material_color(mat):
    color = tuple(mat.diffuse_color) if mat else (1, 1, 1, 1)
    try:
        color = tuple(next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED").inputs["Base Color"].default_value)
    except (AttributeError, StopIteration, KeyError):
        pass
    return color


def save_material_texture(mat, path):
    """Write one texture per material; never combine face materials into an atlas."""
    image = material_image(mat)
    if image:
        try:
            save_skin(image, path)
            return image.name
        except Exception:
            pass
    image = bpy.data.images.new("MI material color", 1, 1, alpha=True, float_buffer=False)
    image.pixels[:] = material_color(mat)
    save_skin(image, path)
    bpy.data.images.remove(image)
    return ""


def save_white_texture(path):
    image = bpy.data.images.new("MI untextured white", 1, 1, alpha=True, float_buffer=False)
    image.pixels[:] = (1, 1, 1, 1)
    save_skin(image, path)
    bpy.data.images.remove(image)


def mesh_data(obj, arm, indices, stream, keep_materials, textures, used, material_groups=None, face_offset=None):
    mesh = obj.data
    mesh.calc_loop_triangles()
    if hasattr(mesh, "calc_normals_split"):
        mesh.calc_normals_split()
    relative = arm.matrix_world.inverted() @ obj.matrix_world
    if face_offset is not None:
        # Ice Cube parents detached face layers to the armature and stores
        # their visible placement in matrix_basis, while matrix_parent_inverse
        # cancels it in matrix_world. Preserve that local placement so eyes,
        # brows and teeth stay on the front of Head Faceless.
        if obj.parent == arm and obj.parent_type == "OBJECT":
            # The internal deformable Head mesh is deliberately kept at the
            # armature origin by its parent inverse. Its matrix_basis contains
            # the canceled placement (2.8 units on the source rig), so using
            # it here shifts the mouth skin away from its bind space and
            # stretches the face when its weighted lip bones move.
            if obj.name != "Head":
                relative = obj.matrix_basis.copy()
        else:
            relative = face_offset @ relative
    normals = relative.to_3x3().inverted().transposed()
    groups = {g.index: indices[g.name] for g in obj.vertex_groups if g.name in indices}
    mouth_groups = ({g.index for g in obj.vertex_groups
                     if g.name.startswith(("Left Mouth", "Right Mouth", "Center Mouth", "Mouth Upper", "Mouth Lower"))}
                    if obj.name == "Head" else set())
    uv = mesh.uv_layers.active
    materials = []
    for slot in (obj.material_slots if keep_materials else []):
        mat = slot.material
        images = [bpy.path.abspath(n.image.filepath) for n in mat.node_tree.nodes
                  if n.type == "TEX_IMAGE" and n.image] if textures and mat and mat.use_nodes else []
        materials.append(dict(name=slot.name, images=images,
                              group=(material_groups or {}).get((obj.name, len(materials)), 0)))
    samples = [cage_sampler(obj, lat, indices) for lat in cages(obj, arm)]
    rigid = face_rigid_bone(obj, arm, indices, face_offset)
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
        if mouth_groups:
            if not any(group.group in mouth_groups and group.weight > 1e-6
                       for vertex_index in tri.vertices for group in mesh.vertices[vertex_index].groups):
                continue
        faces.append(tri.material_index)
        material_group = material_groups.get((obj.name, tri.material_index), 0) if material_groups else 0
        for i in tri.loops:
            loop = mesh.loops[i]
            vertex = mesh.vertices[loop.vertex_index]
            pos = (relative @ vertex.co) * 16
            normal = (normals @ loop.normal).normalized()
            u, v = uv.data[i].uv if uv else (0, 0)
            weights = cache[vertex.index]
            total = sum(w for _, w in weights)
            stream.write(struct.pack("<8fII", *pos, *normal, u, 1-v, material_group, len(weights)))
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


def face_rigid_bone(obj, arm, indices, face_offset=None):
    """Return the fallback deform bone for detached Ice Cube face meshes."""
    if obj.parent == arm and obj.parent_type == "BONE" and obj.parent_bone in indices:
        return indices[obj.parent_bone]
    if obj.name == "Head" or face_offset is not None:
        return indices.get("Head")
    return None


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
        tracks[target]["rig_ik_default"] = bool(arm[key])
        tracks[target]["rig_stretch"] = bool(arm.get(key.replace("_ik", "_stretch"), any(
            c.type == "IK" and c.use_stretch for p in arm.pose.bones
            if p.name.startswith(prefix) for c in p.constraints)))
        tracks[target]["rig_mode_target"] = tracks[target]["id"]
        tracks[target]["rig_mode_role"] = 3
        tracks[target]["rig_mode_gizmo_hidden"] = not bool(arm[key])
        for i, role in ((upper, 2), (lower, 2), (pole, 1), (roll, 1)):
            if i < 0:
                continue
            tracks[i]["rig_mode_target"] = tracks[target]["id"]
            tracks[i]["rig_mode_role"] = role
            tracks[i]["rig_mode_hidden"] = bool(arm[key]) != (role == 1)
        chains.append(dict(tip=index.get(prefix+" Tweak 6",-1), upper=upper, lower=lower, target=target, pole=pole,
                           pole_parent=index.get(bones[pole].parent.name,-1) if bones[pole].parent else -1, end=end,
                           twist=twist, base=base, root=index["Root"], roll=roll,
                           stretch=bool(arm.get(key.replace("_ik", "_stretch"), any(
                               c.type == "IK" and c.use_stretch for p in arm.pose.bones
                               if p.name.startswith(prefix) for c in p.constraints))),
                           ik=bool(arm[key]), spline=spline))
        visible.update([upper,lower,end,twist])
        # Export both mode controllers even when this limb starts in FK.
        # Visibility flags hide the inactive mode, but its wires must exist so
        # switching to IK can actually reveal the target and pole.
        visible.update([target,pole,roll])
    for i,b in enumerate(bones):
        pose = arm.pose.bones[b.name]
        show = not b.hide and (not b.collections or any(c.is_visible_effectively for c in b.collections))
        if chains:
            face = has_face and (b.name in {"Mouth", "Mouth Upper", "Mouth Lower", "Mouth Left", "Mouth Right",
                    "Eye Position", "Eyebrow Pos", "Eyebrows", "Eyelid Upper Control", "Eyelid Lower Control"}
                    or b.name in {side+part for side in ("Left ", "Right ") for part in ("Eye", "Iris", "Eyebrow")})
            face = face or (has_face and any(b.name == side + " Mouth " + part + " " + str(n)
                                      for side in ("Left", "Right") for part in ("Upper", "Lower") for n in range(1,4)))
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
                    detail = b.name.endswith((" Twist"," Footroll"," Shoulder"," Wrist Control"," Ankle Control")) or b.name in {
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
    mouth_segments = []
    facial_mappings = []
    if panel and chains:
        drivers = {bones[i].name:i for i in facial}
        for name in BANDS:
            drivers[name] = index[name]
            facial.append(index[name])
        for side in ("Left", "Right"):
            round_index = index["Round Mouth " + side]
            for part in ("Upper", "Lower"):
                for number in range(1,4):
                    name = f"{side} Mouth {part} {number}"
                    pose = arm.pose.bones.get(name)
                    if not pose:
                        continue
                    for constraint in pose.constraints:
                        if (constraint.type != "TRANSFORM" or constraint.target != arm or
                                constraint.subtarget != "Mouth Control" or constraint.map_from != "LOCATION" or
                                constraint.map_to != "LOCATION"):
                            continue
                        segment = dict(bone=index[name], round=round_index,
                            source_min=[0.0, 0.0], source_max=[0.0, 0.0],
                            target_min=[0.0, 0.0], target_max=[0.0, 0.0])
                        mapped = False
                        for axis, channel in enumerate("xy"):
                            lo = getattr(constraint, "from_min_" + channel)
                            hi = getattr(constraint, "from_max_" + channel)
                            if abs(hi - lo) < 1e-6 or getattr(constraint, "map_to_" + channel + "_from") != channel.upper():
                                continue
                            segment["source_min"][axis] = lo
                            segment["source_max"][axis] = hi
                            segment["target_min"][axis] = getattr(constraint, "to_min_" + channel)
                            segment["target_max"][axis] = getattr(constraint, "to_max_" + channel)
                            mapped = True
                        if mapped:
                            mouth_segments.append(segment)
                        break
        facial_sources = {"Left Eye Blink", "Right Eye Blink", "Eyelid Upper Control",
                          "Eyelid Lower Control", "Mouth Control", "Mouth Left", "Mouth Right", "Eyebrows"}
        for pose in arm.pose.bones:
            target_index = index[pose.name]
            for constraint in pose.constraints:
                if (constraint.type != "TRANSFORM" or constraint.target != arm or
                        constraint.subtarget not in facial_sources or constraint.subtarget not in drivers or
                        constraint.map_from != "LOCATION" or constraint.map_to != "LOCATION"):
                    continue
                # The six mouth-segment bones on each side are serialized in
                # mouth_segments with their round-control blend. Do not also
                # apply the same Mouth Control constraints as generic mappings.
                if constraint.subtarget == "Mouth Control" and pose.name.startswith(("Left Mouth ", "Right Mouth ")):
                    continue
                source_index = drivers[constraint.subtarget]
                source_parent = index.get(bones[source_index].parent.name, -1) if bones[source_index].parent else -1
                for output_axis, channel in enumerate("xyz"):
                    source_channel = getattr(constraint, "map_to_" + channel + "_from").lower()
                    if source_channel not in "xyz":
                        continue
                    input_axis = "xyz".index(source_channel)
                    lo = getattr(constraint, "from_min_" + source_channel)
                    hi = getattr(constraint, "from_max_" + source_channel)
                    out_lo = getattr(constraint, "to_min_" + channel)
                    out_hi = getattr(constraint, "to_max_" + channel)
                    if abs(hi - lo) < 1e-6 or abs(out_hi - out_lo) < 1e-6:
                        continue
                    facial_mappings.append(dict(bone=target_index, source=source_index, parent=source_parent,
                        input_axis=input_axis, output_axis=output_axis, source_min=lo, source_max=hi,
                        target_min=out_lo, target_max=out_hi,
                        extrapolate=constraint.use_motion_extrapolate))
    face_bones = []
    head_index = index.get("Head", -1)
    if has_face and head_index >= 0:
        for i, bone in enumerate(bones):
            parent = bone.parent
            while parent and parent.name != "Head":
                parent = parent.parent
            if parent and i != head_index and bone.use_deform:
                face_bones.append(i)
    return dict(chains=chains, face=face_bones, drivers=drivers, mouth_segments=mouth_segments,
                facial_mappings=facial_mappings,
                head=index.get("Head",-1), squish=index.get("Head Squish",-1),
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
    texture_issues = []
    tracks = []
    warnings = set()
    for number, arm in enumerate(arms):
        template = uid()
        used = set()
        rig_material_textures = []
        root = timeline(arm.name, "root", number, template, arm.matrix_world if transforms else Matrix.Identity(4))
        # Minecraft skin maps use transparent pixels for empty UV regions.
        # The app's project-wide alpha default may treat those as opaque black,
        # so Blender rig instances use the explicit blend alpha mode.
        root["alpha_mode"] = 0
        if transforms and arm.matrix_world.to_3x3().determinant() < 0:
            warnings.add("Mirrored armature axes may reverse rotation handles.")
        root["rig_index"] = -1
        tracks.append(root)
        bones = list(arm.data.bones)
        ids = {b.name: uid() for b in bones}
        indices = {}
        metadata = []
        with (folder / f"{number}.bin").open("wb") as stream:
            stream.write(struct.pack("<4sI", b"MIR2", len(bones)))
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
                sources = face_sources(arm) if hierarchy and materials and textures else {}
                # The internal Head is a hidden Blender driver cube at the
                # origin. Exporting it creates the large black block around
                # the real visible Head Faceless shell.
                if sources:
                    objects = [o for o in objects if o not in sources and o.name != "Head"] + sources
                head_shell = scene.objects.get("Head Faceless") if sources else None
                face_offset = arm.matrix_world.inverted() @ head_shell.matrix_world if head_shell else None
                material_groups = {}
                if materials and textures and any(obj.material_slots for obj in objects):
                    tex_id = uid()
                    tex_filename = "rig_" + tex_id + ".png"
                    save_white_texture(folder / tex_filename)
                    resources.append(dict(id=tex_id, type="texture", filename=tex_filename))
                    rig_material_textures.append(tex_id)
                for obj in objects:
                    if any(cages(obj,arm)):
                        warnings.add("Lattice weights are projected to bones. Spline constraints and corrective cages are approximated.")
                    for slot_index, slot in enumerate(obj.material_slots if materials and textures else []):
                        group = len(rig_material_textures)
                        material_groups[(obj.name, slot_index)] = group
                        tex_id = uid()
                        tex_filename = "rig_" + tex_id + ".png"
                        missing_image = missing_material_image(slot.material)
                        save_material_texture(slot.material, folder / tex_filename)
                        resources.append(dict(id=tex_id, type="texture", filename=tex_filename))
                        if missing_image:
                            texture_issues.append(dict(filename=tex_filename, object=obj.name,
                                material=slot.name, source=bpy.path.abspath(missing_image.filepath)))
                        rig_material_textures.append(tex_id)
                    if any(m.type != "ARMATURE" or m.use_deform_preserve_volume or
                           m.use_bone_envelopes or m.vertex_group for m in obj.modifiers):
                        warnings.add("Modifiers, masks, envelopes and preserve volume are not evaluated.")
                    if obj.data.shape_keys:
                        warnings.add("Only base geometry is imported for shape keys.")
                    associated.append(mesh_data(obj, arm, indices, stream, materials, textures, used,
                                                material_groups, face_offset if obj in sources else None))
                if sources:
                    warnings.add("Ice Cube facial materials are exported as separate textures; Blender drivers and constraints are approximated.")
            if arm.animation_data or any(p.constraints for p in arm.pose.bones):
                warnings.add("Actions and constraints are omitted. Bones start at rest.")
            profile = control_profile(arm, bones, tracks[-len(bones):], used,
                                      bool(arm.get("face_rig"))) if hierarchy else {}
            root["rig_metadata"] = json.dumps(dict(version=1, bones=metadata, meshes=associated, controls=profile),
                                              ensure_ascii=False, allow_nan=False)
            root["rig_material_textures"] = rig_material_textures
        templates.append(dict(id=template, type="cube", name=arm.name, shape=dict(
            tex="null", tex_material="null", tex_normal="null", closed=True,
            tex_hrepeat=1, tex_vrepeat=1, detail=32)))
    package = dict(format=38, rig_version=1, timelines=tracks, warnings=sorted(warnings),
                   templates=templates, resources=resources, texture_issues=texture_issues)
    (folder / "rig.json").write_text(json.dumps(package, ensure_ascii=False, allow_nan=False), "utf8")


if __name__ == "__main__":
    folder, mode = sys.argv[sys.argv.index("--")+1:]
    try:
        export(Path(folder), *(flag == "1" for flag in mode.split(",")))
    except Exception as exc:
        Path(folder, "error.txt").write_text(str(exc), "utf8")
        raise


