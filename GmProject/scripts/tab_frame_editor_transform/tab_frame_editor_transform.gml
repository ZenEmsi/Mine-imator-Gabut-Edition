function rig_root_for(track)
{
	while (track != app && track.rig_index >= 0)
		track = track.parent
	if (track != app && track.rig_index = -1)
		return track
	return null
}

function rig_detail_hidden(track)
{
	if (track.rig_tool < 3 || track.rig_mode_role = 2)
        return false
    var ownertrack = rig_root_for(track);
    return ownertrack != null && !ownertrack.rig_details
}

/// Track whose horizontal position blends a limb from FK to IK. Rigs of earlier
/// versions have a fixed mode instead
function rig_influence_track(target)
{
	var roottrack = rig_root_for(target);
	if (roottrack = null)
		return null
	for (var i = 0; i < ds_list_size(roottrack.tree_list); i++)
	{
		var child = roottrack.tree_list[|i];
		if (child.rig_mode_role = 4 && child.rig_mode_target = target.save_id)
			return child
	}
	return null
}

function rig_index_track(track, index)
{
	if (track.rig_index = index)
		return track
	for (var i = 0; i < ds_list_size(track.tree_list); i++)
	{
		var found = rig_index_track(track.tree_list[|i], index);
		if (found != null)
			return found
	}
	return null
}

// Whether a limb currently uses its IK controls
function rig_limb_uses_ik(target)
{
	var influence = rig_influence_track(target);
	if (influence != null)
		return influence.value[e_value.POS_X] >= 0.5
	return target.rig_solver = 2 || (target.rig_solver = 0 && target.rig_ik_default)
}

/// Switches a limb at the marker. The controls of the other system are placed
/// where the limb is, so that the pose stays as it was
function action_rig_limb(useik, target)
{
	var roottrack = rig_root_for(target);
	var influence = rig_influence_track(target);
	if (roottrack = null || influence = null || !blender_begin(roottrack, roottrack.rig_skin, roottrack.rig_metadata))
		return 0

	var bones = ds_map_create();
	var posx, posy, posz, rotx, roty, rotz, scax, scay, scaz;
	posx = ds_map_create()
	posy = ds_map_create()
	posz = ds_map_create()
	rotx = ds_map_create()
	roty = ds_map_create()
	rotz = ds_map_create()
	scax = ds_map_create()
	scay = ds_map_create()
	scaz = ds_map_create()

	// Upper, lower and hand or foot for FK, target and pole for IK
	var first, last;
	first = useik ? 3 : 0
	last = useik ? 4 : 2
	for (var part = first; part <= last; part++)
	{
		var index = blender_limb(roottrack, target.rig_index, part);
		if (index < 0)
			continue
		var bone = rig_index_track(roottrack, index);
		if (bone = null)
			continue
		var pose = blender_limb_pose(roottrack, target.rig_index, part);
		bones[?bone.id] = true
		posx[?bone.id] = pose[0]
		posy[?bone.id] = pose[1]
		posz[?bone.id] = pose[2]
		// Turn the short way from the current angles
		rotx[?bone.id] = bone.value[e_value.ROT_X] + angle_difference_fix(pose[4], bone.value[e_value.ROT_X])
		roty[?bone.id] = bone.value[e_value.ROT_Y] + angle_difference_fix(pose[5], bone.value[e_value.ROT_Y])
		rotz[?bone.id] = bone.value[e_value.ROT_Z] + angle_difference_fix(pose[6], bone.value[e_value.ROT_Z])
		scax[?bone.id] = pose[8]
		scay[?bone.id] = pose[9]
		scaz[?bone.id] = pose[10]
	}
	bones[?influence.id] = true
	posx[?influence.id] = useik ? 1 : 0

	tl_value_set_start(action_rig_limb, false, true, roottrack, bones)
	rig_face_preset_channel(e_value.POS_X, posx)
	rig_face_preset_channel(e_value.POS_Y, posy)
	rig_face_preset_channel(e_value.POS_Z, posz)
	rig_face_preset_channel(e_value.ROT_X, rotx)
	rig_face_preset_channel(e_value.ROT_Y, roty)
	rig_face_preset_channel(e_value.ROT_Z, rotz)
	rig_face_preset_channel(e_value.SCA_X, scax)
	rig_face_preset_channel(e_value.SCA_Y, scay)
	rig_face_preset_channel(e_value.SCA_Z, scaz)
	tl_value_set_done()

	ds_map_destroy(bones)
	ds_map_destroy(posx)
	ds_map_destroy(posy)
	ds_map_destroy(posz)
	ds_map_destroy(rotx)
	ds_map_destroy(roty)
	ds_map_destroy(rotz)
	ds_map_destroy(scax)
	ds_map_destroy(scay)
	ds_map_destroy(scaz)
}

function rig_mode_apply(track, targetid, useik)
{
	if (track.rig_mode_target = targetid && track.rig_mode_role > 0)
	{
		track.rig_mode_hidden = false
		if (track.rig_mode_role = 1)
			track.rig_mode_hidden = !useik
		else if (track.rig_mode_role = 2)
			track.rig_mode_hidden = useik
		track.rig_mode_gizmo_hidden = track.rig_mode_hidden
		if (track.rig_mode_role = 3)
			track.rig_mode_gizmo_hidden = !useik
	}
	for (var i = 0; i < ds_list_size(track.tree_list); i++)
		rig_mode_apply(track.tree_list[|i], targetid, useik)
}

function action_rig_details(unused)
{
    var ownertrack = rig_root_for(tl_edit);
    if (ownertrack != null)
    {
        ownertrack.rig_details = !ownertrack.rig_details
        tl_update_list()
        render_world_changed()
    }
}

function action_rig_mode(mode, target = null)
{
	var mode_track = tl_edit
	if (history_undo || history_redo)
		mode_track = save_id_find(history_data.save_var_save_id[0])
	else if (target != null)
		mode_track = target
	else if (tl_edit.rig_mode_target != "")
		mode_track = save_id_find(tl_edit.rig_mode_target)
	if (mode_track = null || mode_track = noone)
		return 0
	if (!history_undo && !history_redo && rig_influence_track(mode_track) != null)
	{
		action_rig_limb(mode = 2, mode_track)
		return 0
	}

	if (history_undo || history_redo)
	{
		with (history_data)
			with (save_id_find(save_var_save_id[0]))
				rig_solver = history_undo ? other.save_var_old_value[0] : other.save_var_new_value[0]
	}
	else
	{
		with (history_save_var_start(action_rig_mode, false))
			history_save_var(mode_track, mode_track.rig_solver, mode)
		mode_track.rig_solver = mode
	}
	var ownertrack = rig_root_for(mode_track)
	if (ownertrack != null)
	{
		var useik = mode_track.rig_solver = 2 || (mode_track.rig_solver = 0 && mode_track.rig_ik_default)
		rig_mode_apply(ownertrack, mode_track.save_id, useik)
		tl_update_list()
	}
	render_world_changed()
}

function action_rig_stretch(unused, target = null)
{
	var mode_track = tl_edit
	if (history_undo || history_redo)
		mode_track = save_id_find(history_data.save_var_save_id[0])
	else if (target != null)
		mode_track = target
	else if (tl_edit.rig_mode_target != "")
		mode_track = save_id_find(tl_edit.rig_mode_target)
	if (mode_track = null || mode_track = noone || mode_track.rig_solver < 0)
		return 0

	if (history_undo || history_redo)
	{
		with (history_data)
			with (save_id_find(save_var_save_id[0]))
				rig_stretch = history_undo ? other.save_var_old_value[0] : other.save_var_new_value[0]
	}
	else
	{
		var stretch = mode_track.rig_stretch < 0 || !mode_track.rig_stretch
		with (history_save_var_start(action_rig_stretch, false))
			history_save_var(mode_track, mode_track.rig_stretch, stretch)
		mode_track.rig_stretch = stretch
	}
	render_world_changed()
}

function action_rig_reset(whole)
{
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null)
		return 0

	tl_value_set_start(action_rig_reset, false, true, whole ? roottrack : 0)
	for (var axis = X; axis <= Z; axis++)
	{
		tl_value_set(e_value.POS_X + axis, 0)
		tl_value_set(e_value.ROT_X + axis, 0)
		tl_value_set(e_value.SCA_X + axis, 1)
	}
	tl_value_set_done()
}

/// Face sliders for Blender rigs. Each one keys a single control bone
function rig_find_bone(track, name)
{
	if (track.name = name && track.rig_index >= 0)
		return track
	for (var i = 0; i < ds_list_size(track.tree_list); i++)
	{
		var found = rig_find_bone(track.tree_list[|i], name);
		if (found != null)
			return found
	}
	return null
}

function rig_face_set(bonename, vid, value, add)
{
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null)
		return 0
	var bone = rig_find_bone(roottrack, bonename);
	if (bone = null)
		return 0

	// Edit the control bone without changing the selection
	frame_editor_inline_begin(tl_edit, bone)
	tl_value_set_start(rig_face_set, true)
	tl_value_set(vid, value, add)
	tl_value_set_done()
	frame_editor_inline_end()
}

function action_rig_face_mouth_open(value, add)
{
	axis_edit = 1
	rig_face_set("Mouth Control", e_value.POS_Y, value, add)
}

function action_rig_face_mouth_wide(value, add)
{
	axis_edit = 0
	rig_face_set("Mouth Control", e_value.POS_X, value, add)
}

function action_rig_face_corner_left(value, add)
{
	axis_edit = 1
	rig_face_set("Mouth Left", e_value.POS_Y, value, add)
}

function action_rig_face_corner_right(value, add)
{
	axis_edit = 1
	rig_face_set("Mouth Right", e_value.POS_Y, value, add)
}

function action_rig_face_teeth_upper(value, add)
{
	axis_edit = 1
	rig_face_set("Teeth Upper M", e_value.POS_Y, value, add)
}

function action_rig_face_teeth_lower(value, add)
{
	axis_edit = 1
	rig_face_set("Teeth Lower M", e_value.POS_Y, value, add)
}

function action_rig_face_blink_left(value, add)
{
	axis_edit = 1
	rig_face_set("Left Eye Blink", e_value.POS_Y, -value, add)
}

function action_rig_face_blink_right(value, add)
{
	axis_edit = 1
	rig_face_set("Right Eye Blink", e_value.POS_Y, -value, add)
}

function action_rig_face_brow_height(value, add)
{
	axis_edit = 1
	rig_face_set("Eyebrows", e_value.POS_Y, value, add)
}

function action_rig_face_brow_left(value, add)
{
	axis_edit = 2
	rig_face_set("Left Eyebrow", e_value.ROT_Z, -value, add)
}

function action_rig_face_brow_right(value, add)
{
	axis_edit = 2
	rig_face_set("Right Eyebrow", e_value.ROT_Z, value, add)
}

// A preset writes the three channels together so Undo restores the entire expression
function rig_face_preset_channel(vid, values)
{
	if (self.id = noone)
		return 0
	var targets = ds_map_create()
	for (var t = 0; t < history_data.tl_set_amount; t++)
	{
		var track = save_id_find(history_data.tl_set_save_id[t])
		targets[?track.id] = ds_map_exists(values, track.id) ? values[?track.id] : track.value[vid]
	}
	for (var k = 0; k < history_data.kf_set_amount; k++)
	{
		var ownertrack = save_id_find(history_data.kf_set_tl_save_id[k])
		var frame = ownertrack.keyframe_list[|history_data.kf_set_index[k]]
		targets[?frame.id] = ds_map_exists(values, ownertrack.id) ? values[?ownertrack.id] : frame.value[vid]
	}
	tl_value_set(vid, 0, false, false, targets)
	ds_map_destroy(targets)
}

function action_rig_face_preset(preset)
{
	var roottrack = rig_root_for(tl_edit)
	if (roottrack = null)
		return 0

	// Neutral, angry, happy, surprised, sad
	var widths = [0, 3.2, 3.2, -3, 0]
	var openings = [0, -2.7, -1.8, -4.5, -0.6]
	var corners = [0, -1, 1.4, 0, -1.4]
	var upperteeth = [0, -0.8, -0.4, 0, 0]
	var lowerteeth = [0, 0.8, 0, 0, 0]
	var blinks = [0, -0.5, -0.8, 1.6, -0.8]
	var heights = [0, -0.7, 0.4, 1.0, 0]
	var angles = [0, 18, 0, 0, -16]
	var names = ["Mouth Control", "Mouth Left", "Mouth Right", "Teeth Upper M", "Teeth Lower M",
		"Left Eye Blink", "Right Eye Blink", "Eyebrows", "Left Eyebrow", "Right Eyebrow"]
	var offsets = [openings[preset], corners[preset], corners[preset], upperteeth[preset],
		lowerteeth[preset], blinks[preset], blinks[preset], heights[preset]]
	var bones = ds_map_create()
	var posx = ds_map_create()
	var posy = ds_map_create()
	var rotz = ds_map_create()
	for (var i = 0; i < array_length(names); i++)
	{
		var bone = rig_find_bone(roottrack, names[i])
		if (bone = null)
			continue
		bones[?bone.id] = true
		if (i = 0)
			posx[?bone.id] = widths[preset]
		if (i < array_length(offsets))
			posy[?bone.id] = offsets[i]
		else
			rotz[?bone.id] = (i = 8 ? -1 : 1) * angles[preset]
	}
	tl_value_set_start(action_rig_face_preset, false, true, roottrack, bones)
	rig_face_preset_channel(e_value.POS_X, posx)
	rig_face_preset_channel(e_value.POS_Y, posy)
	rig_face_preset_channel(e_value.ROT_Z, rotz)
	tl_value_set_done()
	ds_map_destroy(bones)
	ds_map_destroy(posx)
	ds_map_destroy(posy)
	ds_map_destroy(rotz)
}

function rig_face_eye_name(style)
{
	var names = ["Original", "Double sparkle", "Star sparkle", "Big pupil", "Small pupil", "No pupil", "Heart"];
	return names[clamp(style, 0, 6)]
}

function rig_face_lash_name(style)
{
	var names = ["As imported", "None", "Standard", "Andromeda", "Bushy"];
	return names[clamp(style, 0, 4)]
}

function action_ice_lookx(value, add)
{
	axis_edit = X
	rig_face_set("Eyes", e_value.POS_X, value, add)
}

function action_ice_looky(value, add)
{
	axis_edit = Y
	rig_face_set("Eyes", e_value.POS_Y, value, add)
}

function action_ice_bendleft(value, add)
{
	axis_edit = Y
	rig_face_set("Left Eyebrow Bend", e_value.POS_Y, value, add)
}

function action_ice_bendright(value, add)
{
	axis_edit = Y
	rig_face_set("Right Eyebrow Bend", e_value.POS_Y, value, add)
}

function action_ice_tongue(value, add)
{
	axis_edit = Y
	rig_face_set("Tongue Bendy Tail", e_value.POS_Y, value, add)
}

function action_ice_torso(value, add)
{
	axis_edit = X
	rig_face_set("Body Top Bend", e_value.ROT_X, value, add)
}

function action_ice_side(value, add)
{
	axis_edit = Z
	rig_face_set("Body Top Bend", e_value.ROT_Z, value, add)
}

function action_ice_twist(value, add)
{
	axis_edit = Y
	rig_face_set("Body Top Bend", e_value.ROT_Y, value, add)
}

function action_ice_hip(value, add)
{
	axis_edit = Y
	rig_face_set("Hip", e_value.ROT_Y, value, add)
}

function action_ice_upperlid(value, add)
{
	axis_edit = Y
	rig_face_set("Eyelid Upper Control", e_value.POS_Y, value, add)
}

function action_ice_lowerlid(value, add)
{
	axis_edit = Y
	rig_face_set("Eyelid Lower Control", e_value.POS_Y, value, add)
}

function action_ice_page(page)
{
	app.frame_editor.ice_panel.ice_page = page
}

function ice_section(key)
{
	tab_control_switch()
	draw_button_collapse(key, collapse_map[?key], null, true, key)
	tab_next()
	return collapse_map[?key]
}

function action_ice_detail(level)
{
	var roottrack = rig_root_for(tl_edit)
	if (roottrack != null && roottrack.rig_details != level)
		action_rig_details(0)
}

function action_ice_eye(style)
{
	axis_edit = Z
	rig_face_set("Face Panel", e_value.POS_Z, style, false)
}

function action_ice_lash(style)
{
	axis_edit = Z
	rig_face_set("Left Eye Blink", e_value.POS_Z, style, false)
}

function ice_select_button(roottrack, bonename, caption)
{
	var bone = rig_find_bone(roottrack, bonename)
	if (bone != null && !bone.lock && !bone.hide)
		togglebutton_add(caption, null, bone, bone = tl_edit, action_tl_select_single)
}

function ice_limb(roottrack, prefix, caption)
{
	var target = rig_find_bone(roottrack, prefix + " IK")
	if (target = null || target.rig_solver < 0)
		return 0
	var mode = target.rig_solver
	var useik = rig_limb_uses_ik(target)
	var influence = rig_influence_track(target)
	var stretch = target.rig_stretch > 0
	tab_control_togglebutton()
	if (influence = null)
	{
		togglebutton_add("icauto", null, [target, 0], mode = 0, action_ice_limb)
		togglebutton_add("icfk", null, [target, 1], mode = 1, action_ice_limb)
		togglebutton_add("icik", null, [target, 2], mode = 2, action_ice_limb)
	}
	else
	{
		togglebutton_add("icfk", null, [target, 1], !useik, action_ice_limb)
		togglebutton_add("icik", null, [target, 2], useik, action_ice_limb)
	}
	draw_togglebutton(caption, dx, dy)
	tab_next()
	if (influence != null)
		rig_property_draw(roottrack, influence)
	tab_control(ui_large_height)
	if (useik)
	{
		ice_select_button(roottrack, prefix + " IK", "ictarget")
		ice_select_button(roottrack, prefix + " IK Pole", "icpole")
	}
	else
	{
		ice_select_button(roottrack, prefix + " Upper FK", "icupper")
		ice_select_button(roottrack, prefix + " Lower FK", "iclower")
	}
	draw_togglebutton(caption + "/pose", dx, dy, true, false)
	tab_next()
	tab_control_switch()
	if (draw_switch(caption + "stretch", dx, dy, stretch, null))
		action_rig_stretch(0, target)
	tab_next()
}

function action_ice_limb(choice)
{
	action_rig_mode(choice[1], choice[0])
}

function ice_workflow(roottrack)
{
	tab.rig_panel.property_index = 0
	tab_control_togglebutton()
	togglebutton_add("icbasic", null, false, !roottrack.rig_details, action_ice_detail)
	togglebutton_add("icall", null, true, roottrack.rig_details, action_ice_detail)
	draw_togglebutton("icbones", dx, dy)
	tab_next()
	if (ice_section("icarms"))
	{
		ice_limb(roottrack, "Left Arm", "icarmleft")
		ice_limb(roottrack, "Right Arm", "icarmright")
		tab_control(ui_large_height)
		ice_select_button(roottrack, "Left Fingers Main", "iclefthand")
		ice_select_button(roottrack, "Right Fingers Main", "icrighthand")
		if (array_length(togglebutton_group) > 0)
		{
			draw_togglebutton("icfingers", dx, dy, true, false)
			tab_next()
		}
	}
	if (ice_section("iclegs"))
	{
		ice_limb(roottrack, "Left Leg", "iclegleft")
		ice_limb(roottrack, "Right Leg", "iclegright")
	}
	if (ice_section("icbody"))
	{
		tab_control(ui_large_height)
		ice_select_button(roottrack, "Body Top Bend", "icbend")
		ice_select_button(roottrack, "Waist", "icwaist")
		ice_select_button(roottrack, "Head", "ichead")
		draw_togglebutton("icpose", dx, dy, true, false)
		tab_next()
		var bone
		bone = rig_find_bone(roottrack, "Body Top Bend")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("ictorso", dx, dy, dw, bone.value[e_value.ROT_X], -90, 90, 0, 1, tab.ice_panel.tbx_ictorso, action_ice_torso)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Body Top Bend")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("icside", dx, dy, dw, bone.value[e_value.ROT_Z], -90, 90, 0, 1, tab.ice_panel.tbx_icside, action_ice_side)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Body Top Bend")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("ictwist", dx, dy, dw, bone.value[e_value.ROT_Y], -90, 90, 0, 1, tab.ice_panel.tbx_ictwist, action_ice_twist)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Hip")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("ichip", dx, dy, dw, bone.value[e_value.ROT_Y], -90, 90, 0, 1, tab.ice_panel.tbx_ichip, action_ice_hip)
			tab_next()
		}
	}
	tab_control(ui_large_height)
	if (tl_edit.rig_index >= 0)
		togglebutton_add("icresetbone", null, false, false, action_rig_reset)
	togglebutton_add("icreset", null, true, false, action_rig_reset)
	draw_togglebutton("icresetbuttons", dx, dy, true, false)
	tab_next()
}

// Sliders of the body, which earlier rigs do not have
function ice_shapes(roottrack)
{
	tab.rig_panel.property_index = 0
	for (var i = 0; i < ds_list_size(roottrack.tree_list); i++)
	{
		var track = roottrack.tree_list[|i];
		if (track.rig_mode_role = 4 && track.rig_mode_target = "")
			rig_property_draw(roottrack, track)
	}
}

function ice_has_shapes(roottrack)
{
	for (var i = 0; i < ds_list_size(roottrack.tree_list); i++)
		if (roottrack.tree_list[|i].rig_mode_role = 4 && roottrack.tree_list[|i].rig_mode_target = "")
			return true
	return false
}

/// Skin pixels of the head that stand out as boxes, see BlenderExtrude.hpp
function action_rig_extrude(pixels = "", combine = false)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			with (save_id_find(save_var_save_id[0]))
				rig_extrude = history_undo ? other.save_var_old_value[0] : other.save_var_new_value[0]
		axis_edit = X
	}
	else
	{
		var roottrack = rig_root_for(tl_edit);
		if (roottrack = null || roottrack.rig_extrude = pixels)
			return 0
		with (history_save_var_start(action_rig_extrude, combine))
			history_save_var(roottrack, roottrack.rig_extrude, pixels)
		roottrack.rig_extrude = pixels
	}
	render_world_changed()
}

function action_ice_extrude_layer(layer)
{
	app.frame_editor.ice_panel.extrude_layer = layer
}

function action_ice_extrude_side(side)
{
	app.frame_editor.ice_panel.extrude_side = side
}

function action_ice_extrude_width(value, add)
{
	var panel = app.frame_editor.ice_panel;
	panel.extrude_width = clamp(panel.extrude_width * add + value, 0.1, 16)
}

// First pixel of a side: front, right, back, left, top and bottom
function ice_extrude_first(layer, side)
{
	var columns = [8, 0, 24, 16, 8, 16];
	return layer * 512 + (side < 4 ? 8 : 0) * 32 + columns[side]
}

function action_ice_extrude_tool(tool)
{
	var panel = app.frame_editor.ice_panel;
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null)
		return 0

	var pixels = roottrack.rig_extrude;
	if (tool < 2)
	{
		// Extrude or clear the whole side
		var first = ice_extrude_first(panel.extrude_layer, panel.extrude_side);
		for (var row = 0; row < 8; row++)
			for (var column = 0; column < 8; column++)
				pixels = blender_extrude_set(pixels, first + row * 32 + column, tool = 0 ? panel.extrude_width : 0)
	}
	else
		pixels = blender_extrude_all(pixels, panel.extrude_layer, tool = 2 ? panel.extrude_width : 0)
	axis_edit = X
	action_rig_extrude(pixels, false)
}

function ice_can_extrude(roottrack)
{
	return blender_begin(roottrack, roottrack.rig_skin, roottrack.rig_metadata) && blender_extrude_material(roottrack) >= 0
}

function action_ice_extrude_mode(bending)
{
	app.frame_editor.ice_panel.extrude_bending = bending
}

function action_ice_extrude_part(part)
{
	app.frame_editor.ice_panel.extrude_part = part
}

// Extruded pixels after a change of the current part, kept apart from painting
// in the history
function ice_extrude_bent(what, value)
{
	var roottrack = rig_root_for(tl_edit);
	axis_edit = Y
	return blender_extrude_set_bend(roottrack.rig_extrude, app.frame_editor.ice_panel.extrude_part, what, value)
}

function action_ice_bend_angle(value, add)
{
	var roottrack = rig_root_for(tl_edit);
	var angle = blender_extrude_bend(roottrack.rig_extrude, app.frame_editor.ice_panel.extrude_part, 0);
	var pixels = ice_extrude_bent(0, angle * add + value);

	// Dragging makes one step per part
	axis_edit = Z + app.frame_editor.ice_panel.extrude_part
	action_rig_extrude(pixels, true)
	axis_edit = X
}

function action_ice_bend_from(edge)
{
	action_rig_extrude(ice_extrude_bent(1, edge), false)
}

function action_ice_bend_remove(unused)
{
	action_rig_extrude(ice_extrude_bent(2, 0), false)
}

// Click or drag over the squares to extrude them with the current width.
// Starting on a square that already has this width makes them flat again
function ice_extrude_paint(roottrack, pixel)
{
	var panel = tab.ice_panel;
	var depth = blender_extrude_get(roottrack.rig_extrude, pixel, 0);
	if (mouse_left_pressed)
	{
		panel.extrude_paint = abs(depth - panel.extrude_width) < 0.01 ? 0 : panel.extrude_width
		action_rig_extrude(blender_extrude_set(roottrack.rig_extrude, pixel, panel.extrude_paint), false)
	}
	else if (mouse_left && panel.extrude_paint != null && abs(depth - panel.extrude_paint) >= 0.01)
		action_rig_extrude(blender_extrude_set(roottrack.rig_extrude, pixel, panel.extrude_paint), true)
}

// Click or drag over the squares to add them to the current part or to take
// them out. A square of another part selects that part
function ice_extrude_paint_part(roottrack, pixel)
{
	var panel = tab.ice_panel;
	var part = blender_extrude_get(roottrack.rig_extrude, pixel, 1);
	if (mouse_left_pressed)
	{
		if (part > 0 && part != panel.extrude_part)
		{
			panel.extrude_part = part
			return 0
		}
		panel.extrude_paint = part > 0 ? 0 : panel.extrude_part
		action_rig_extrude(blender_extrude_assign(roottrack.rig_extrude, pixel, panel.extrude_paint, panel.extrude_width), false)
	}
	else if (mouse_left && panel.extrude_paint != null && part != panel.extrude_paint && (part = 0 || part = panel.extrude_part))
		action_rig_extrude(blender_extrude_assign(roottrack.rig_extrude, pixel, panel.extrude_paint, panel.extrude_width), true)
}

function ice_extrude_grid(roottrack, first, xx, yy, cell)
{
	var panel = tab.ice_panel;
	var size = cell * 8;
	var hovercolumn = -1, hoverrow = -1;
	if (!mouse_left)
		panel.extrude_paint = null

	if (content_mouseon && app_mouse_box(xx, yy, size, size))
	{
		mouse_cursor = cr_handpoint
		hovercolumn = clamp(floor((mouse_x - xx) / cell), 0, 7)
		hoverrow = clamp(floor((mouse_y - yy) / cell), 0, 7)
		axis_edit = X
		if (panel.extrude_bending)
			ice_extrude_paint_part(roottrack, first + hoverrow * 32 + hovercolumn)
		else
			ice_extrude_paint(roottrack, first + hoverrow * 32 + hovercolumn)
	}

	// Show the skin that the rig is drawn with
	var tex;
	var diffuseasset = roottrack.value_inherit[e_value.TEXTURE_OBJ]
	if (diffuseasset != 0 && rig_is_skin(diffuseasset))
		tex = rig_material_image(diffuseasset)
	else
		with (roottrack.temp)
			tex = temp_get_shape_tex(temp_get_shape_texobj(diffuseasset))
	shader_texture_surface = false
	if (tex = spr_shape)
	{
		var texobj = save_id_find(roottrack.rig_material_textures[blender_extrude_material(roottrack)]);
		if (texobj != null)
			tex = rig_material_image(texobj)
	}
	var left = first mod 32 + (first >= 512 ? 32 : 0);
	var top = (first mod 512) div 32;
	var pixelwid = texture_width(tex) / 64;
	var pixelhei = texture_height(tex) / 64;
	draw_box(xx, yy, size, size, false, c_level_bottom, 1)
	draw_texture_start()
	draw_texture_part(tex, xx, yy, left * pixelwid, top * pixelhei, 8 * pixelwid, 8 * pixelhei, cell / pixelwid, cell / pixelhei)
	draw_texture_done()

	var prevalpha = draw_get_alpha();
	draw_set_alpha(prevalpha * 0.35)
	for (var i = 1; i < 8; i++)
	{
		draw_line_color(xx + i * cell, yy, xx + i * cell, yy + size, c_text_main, c_text_main)
		draw_line_color(xx, yy + i * cell, xx + size, yy + i * cell, c_text_main, c_text_main)
	}
	draw_set_alpha(prevalpha)

	draw_set_font(font_digits)
	for (var row = 0; row < 8; row++)
		for (var column = 0; column < 8; column++)
		{
			var boxx = xx + column * cell;
			var boxy = yy + row * cell;
			var depth = blender_extrude_get(roottrack.rig_extrude, first + row * 32 + column, 0);
			var part = blender_extrude_get(roottrack.rig_extrude, first + row * 32 + column, 1);
			if (depth > 0)
			{
				// While bending, the squares of the current part stand out
				var strong = !panel.extrude_bending || part = panel.extrude_part;
				draw_box(boxx, boxy, cell, cell, false, c_accent, strong ? 0.45 : 0.15)
				draw_outline(boxx, boxy, cell, cell, 2, c_accent, strong ? 1 : 0.4, true)
				var label = panel.extrude_bending ? (part > 0 ? string(part) : "") : string_decimals(depth);
				if (cell >= 24 && label != "")
					draw_label(label, boxx + cell / 2, boxy + cell / 2, fa_center, fa_middle, c_white, 1)
			}
			if (row = hoverrow && column = hovercolumn)
				draw_outline(boxx, boxy, cell, cell, 2, c_text_main, 1, true)
		}
}

// Choose a part and how it bends
function ice_extrude_parts(roottrack)
{
	var panel = tab.ice_panel;

	// Every part in use and a free one after them
	var amount = 1;
	for (var part = 1; part <= 99; part++)
		if (blender_extrude_bend(roottrack.rig_extrude, part, 2) > 0)
			amount = min(part + 1, 99)
	amount = max(amount, panel.extrude_part)
	for (var first = 1; first <= amount; first += 6)
	{
		// Up to six in a row
		var last = min(first + 5, amount);
		if (first = 1)
			tab_control_togglebutton(1, last - first + 1)
		else
		{
			tab_control(ui_large_height)
			togglebutton_columns = last - first + 1
		}
		for (var part = first; part <= last; part++)
			togglebutton_add("icextrudepart" + string(part), null, part, part = panel.extrude_part, action_ice_extrude_part, X,
				blender_extrude_bend(roottrack.rig_extrude, part, 2) > 0 ? string(part) : "+")
		draw_togglebutton("icextrudepart", dx, dy, true, first = 1)
		tab_next()
	}

	if (!(blender_extrude_bend(roottrack.rig_extrude, panel.extrude_part, 2) > 0))
		return 0

	tab_control_meter()
	draw_meter("icbendangle", dx, dy, dw, blender_extrude_bend(roottrack.rig_extrude, panel.extrude_part, 0), -180, 180, 0, 1, panel.tbx_icbendangle, action_ice_bend_angle)
	tab_next()

	var edges = ["icbendtop", "icbendbottom", "icbendleft", "icbendright"];
	tab_control_togglebutton(2)
	for (var i = 0; i < 4; i++)
		togglebutton_add(edges[i], null, i, blender_extrude_bend(roottrack.rig_extrude, panel.extrude_part, 1) = i, action_ice_bend_from)
	draw_togglebutton("icbendfrom", dx, dy)
	tab_next()

	tab_control(ui_large_height)
	togglebutton_add("icbendremove", null, 0, false, action_ice_bend_remove)
	draw_togglebutton("icextrudetools", dx, dy, true, false)
	tab_next()
}

function ice_extrude(roottrack)
{
	var panel = tab.ice_panel;
	tab_control_togglebutton()
	togglebutton_add("icextrudepixels", null, false, !panel.extrude_bending, action_ice_extrude_mode)
	togglebutton_add("icextrudebend", null, true, panel.extrude_bending, action_ice_extrude_mode)
	draw_togglebutton("icextrudemode", dx, dy)
	tab_next()

	tab_control_togglebutton()
	togglebutton_add("icextrudehead", null, 0, panel.extrude_layer = 0, action_ice_extrude_layer)
	togglebutton_add("icextrudehat", null, 1, panel.extrude_layer = 1, action_ice_extrude_layer)
	draw_togglebutton("icextrudelayer", dx, dy)
	tab_next()

	var sides = ["icextrudefront", "icextruderight", "icextrudeback", "icextrudeleft", "icextrudetop", "icextrudebottom"];
	tab_control(ui_large_height * 3)
	for (var i = 0; i < 6; i++)
		togglebutton_add(sides[i], null, i, panel.extrude_side = i, action_ice_extrude_side)
	draw_togglebutton("icextrudeside", dx, dy, true, false)
	tab_next()

	var cell = max(8, floor(min(dw, 256) / 8));
	tab_control(cell * 8)
	if (dy + cell * 8 >= content_y && dy <= content_y + content_height)
		ice_extrude_grid(roottrack, ice_extrude_first(panel.extrude_layer, panel.extrude_side), dx + floor((dw - cell * 8) / 2), dy, cell)
	tab_next()

	if (panel.extrude_bending)
	{
		ice_extrude_parts(roottrack)
		return 0
	}

	tab_control_meter()
	draw_meter("icextrudewidth", dx, dy, dw, panel.extrude_width, 0.1, 8, 1, 0.1, panel.tbx_icextrudewidth, action_ice_extrude_width)
	tab_next()

	tab_control(ui_large_height * 2)
	togglebutton_add("icextrudefill", null, 0, false, action_ice_extrude_tool)
	togglebutton_add("icextrudeclear", null, 1, false, action_ice_extrude_tool)
	togglebutton_add("icextrudeapply", null, 2, false, action_ice_extrude_tool)
	togglebutton_add("icextrudereset", null, 3, false, action_ice_extrude_tool)
	draw_togglebutton("icextrudetools", dx, dy, true, false)
	tab_next()
}

function action_ice_link_eyes(linked)
{
    tl_value_set_start(action_ice_link_eyes, false)
    tl_value_set(e_value.ICE_UNLINKED, linked ? 0 : 1, false)
    if (linked)
    {
        tl_value_set(e_value.ICE_RIGHT_IRIS, tl_edit.value[e_value.ICE_LEFT_IRIS], false)
        tl_value_set(e_value.ICE_RIGHT_IRIS_MIX, tl_edit.value[e_value.ICE_LEFT_IRIS_MIX], false)
    }
    tl_value_set_done()
}

function action_ice_reset_colors(unused)
{
    tl_value_set_start(action_ice_reset_colors, false)
    for (var v = e_value.ICE_LEFT_IRIS; v <= e_value.ICE_GLINT_MIX; v++)
        tl_value_set(v, tl_value_default(v), false)
    tl_value_set_done()
}

function action_ice_left_iris(color)
{
    tl_value_set_start(action_ice_left_iris, true)
    tl_value_set(e_value.ICE_LEFT_IRIS, color, false)
    tl_value_set(e_value.ICE_LEFT_IRIS_MIX, 1, false)
    if (!tl_edit.value[e_value.ICE_UNLINKED])
    {
        tl_value_set(e_value.ICE_RIGHT_IRIS, color, false)
        tl_value_set(e_value.ICE_RIGHT_IRIS_MIX, 1, false)
    }
    tl_value_set_done()
}

function action_ice_right_iris(color)
{
    tl_value_set_start(action_ice_right_iris, true)
    tl_value_set(e_value.ICE_RIGHT_IRIS, color, false)
    tl_value_set(e_value.ICE_RIGHT_IRIS_MIX, 1, false)
    if (!tl_edit.value[e_value.ICE_UNLINKED])
    {
        tl_value_set(e_value.ICE_LEFT_IRIS, color, false)
        tl_value_set(e_value.ICE_LEFT_IRIS_MIX, 1, false)
    }
    tl_value_set_done()
}

function action_ice_pupil(color)
{
    tl_value_set_start(action_ice_pupil, true)
    tl_value_set(e_value.ICE_PUPIL, color, false)
    tl_value_set(e_value.ICE_PUPIL_MIX, 1, false)
    tl_value_set_done()
}

function action_ice_sclera(color)
{
    tl_value_set_start(action_ice_sclera, true)
    tl_value_set(e_value.ICE_SCLERA, color, false)
    tl_value_set(e_value.ICE_SCLERA_MIX, 1, false)
    tl_value_set_done()
}

function action_ice_glint(color)
{
    tl_value_set_start(action_ice_glint, true)
    tl_value_set(e_value.ICE_GLINT, color, false)
    tl_value_set(e_value.ICE_GLINT_MIX, 1, false)
    tl_value_set_done()
}

function ice_eye_colors(roottrack)
{
    frame_editor_inline_begin(tl_edit, roottrack)
    tab_control_switch()
    draw_switch("iclinkeyes", dx, dy, !tl_edit.value[e_value.ICE_UNLINKED], action_ice_link_eyes)
    tab_next()
    tab_control_color()
    draw_button_color("ice_left_iris", dx, dy, dw, tl_edit.value[e_value.ICE_LEFT_IRIS], tl_value_default(e_value.ICE_LEFT_IRIS), false, action_ice_left_iris)
    tab_next()
    tab_control_color()
    draw_button_color("ice_right_iris", dx, dy, dw, tl_edit.value[e_value.ICE_RIGHT_IRIS], tl_value_default(e_value.ICE_RIGHT_IRIS), false, action_ice_right_iris)
    tab_next()
    tab_control_color()
    draw_button_color("ice_pupil", dx, dy, dw, tl_edit.value[e_value.ICE_PUPIL], tl_value_default(e_value.ICE_PUPIL), false, action_ice_pupil)
    tab_next()
    tab_control_color()
    draw_button_color("ice_sclera", dx, dy, dw, tl_edit.value[e_value.ICE_SCLERA], tl_value_default(e_value.ICE_SCLERA), false, action_ice_sclera)
    tab_next()
    tab_control_color()
    draw_button_color("ice_glint", dx, dy, dw, tl_edit.value[e_value.ICE_GLINT], tl_value_default(e_value.ICE_GLINT), false, action_ice_glint)
    tab_next()
    tab_control(ui_large_height)
    togglebutton_add("icresetcolors", null, 0, false, action_ice_reset_colors)
    draw_togglebutton("icresetcolors", dx, dy, true, false)
    tab_next()
    frame_editor_inline_end()
}

function ice_style(roottrack)
{
	if (ice_can_extrude(roottrack) && ice_section("icextrude"))
		ice_extrude(roottrack)
	if (ice_has_shapes(roottrack) && ice_section("icshape"))
		ice_shapes(roottrack)
	var bone = rig_find_bone(roottrack, "Face Panel")
	if (bone != null && ice_section("iceyecolors"))
		ice_eye_colors(roottrack)
	if (bone != null && ice_section("iclook"))
	{
		tab_control(ui_large_height * 4)
		for (var i = 0; i < 7; i++)
			togglebutton_add("iceye" + string(i), null, i, round(bone.value[e_value.POS_Z]) = i, action_ice_eye, Z, rig_face_eye_name(i))
		draw_togglebutton("iclook", dx, dy, true, false)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Left Eye Blink")
	if (bone != null && ice_section("iclashes"))
	{
		tab_control(ui_large_height * 3)
		for (var i = 0; i < 5; i++)
			togglebutton_add("iclash" + string(i), null, i, round(bone.value[e_value.POS_Z]) = i, action_ice_lash, Z, rig_face_lash_name(i))
		draw_togglebutton("iclashes", dx, dy, true, false)
		tab_next()
	}
	if (ice_section("icskin"))
	{
		frame_editor_inline_begin(tl_edit, roottrack)
		tab_frame_editor_texture()
		frame_editor_inline_end()
	}
}

// Import-only settings are drafted per rig. Rebuild on explicit confirmation,
// never on every slider tick. Save both packed payloads in a single undo step.
function action_ice_rebuild(unused = 0)
{
    var ownertrack, newskin, newmeta;
    if (history_undo || history_redo)
    {
        ownertrack = save_id_find(history_data.save_var_save_id[0])
        if (ownertrack = null || ownertrack = noone)
            return 0
        newskin = history_undo ? history_data.save_var_old_value[0] : history_data.save_var_new_value[0]
        newmeta = history_undo ? history_data.save_var_old_value[1] : history_data.save_var_new_value[1]
    }
    else
    {
        ownertrack = rig_root_for(tl_edit)
        if (ownertrack = null)
            return 0
        var sourcefile = blender_ice_file()
        if (sourcefile = "" || !blender_ice_apply(ownertrack, sourcefile, ownertrack.rig_metadata))
            return 0
        newskin = blender_ice_result(false)
        newmeta = blender_ice_result(true)
        with (history_save_var_start(action_ice_rebuild, false))
        {
            history_save_var(ownertrack, ownertrack.rig_skin, newskin)
            history_save_var(ownertrack, ownertrack.rig_metadata, newmeta)
        }
    }
    blender_release(ownertrack)
    ownertrack.rig_skin = newskin
    ownertrack.rig_metadata = newmeta
    render_world_changed()
}

function action_ice_variant(unused)
{
    var ownertrack = rig_root_for(tl_edit)
    var sourcefile = blender_ice_file()
    if (ownertrack != null && sourcefile != "")
        asset_load(sourcefile, ownertrack)
}

function action_ice_option(choice)
{
    var ownertrack = rig_root_for(tl_edit)
    if (ownertrack != null)
        blender_ice_edit(ownertrack, choice[0], choice[1], false)
}

function action_ice_amount(value, add)
{
    var ownertrack = rig_root_for(tl_edit)
    if (ownertrack != null)
        blender_ice_edit(ownertrack, app.frame_editor.ice_panel.ice_option, value, add)
}

function ice_settings(roottrack)
{
    if (!blender_begin(roottrack, roottrack.rig_skin, roottrack.rig_metadata))
        return 0
    var panel = tab.ice_panel
    tab_control(ui_small_height)
    draw_label(text_get("icsethint"), dx, dy + ui_small_height/2, fa_left, fa_middle, c_text_secondary, a_text_secondary, font_label)
    tab_next()
    tab_control(ui_large_height * 2)
    togglebutton_add("icapply", null, 0, false, action_ice_rebuild)
    togglebutton_add("icnewrig", null, 0, false, action_ice_variant)
    togglebutton_add("icrevert", null, [-1,0], false, action_ice_option)
    togglebutton_add("icfromfile", null, [-2,0], false, action_ice_option)
    draw_togglebutton("icsetactions", dx, dy, true, false)
    // Apply and New rig may have replaced the owner or released its cache.
    if (!instance_exists(roottrack) || !blender_begin(roottrack, roottrack.rig_skin, roottrack.rig_metadata))
        return 0
    tab_next()
    tab.rig_panel.property_index = 0
    var sections = ["icsetbody", "icsethead", "icseteyes", "icsetmouth", "icsetemotions"]
    var expanded = false
    for (var i = 0; i < 128; i++)
    {
        var sectionid = blender_ice_option(roottrack, i, 0)
        if (sectionid < 0)
            break
        var choices = blender_ice_option(roottrack, i, 1)
        if (choices < 0)
        {
            expanded = ice_section(sections[sectionid])
            continue
        }
        if (!expanded)
            continue
        var key = "icsetting" + string(i)
        var channel = blender_ice_option(roottrack, i, 6)
        if (channel >= 0)
        {
            var live = null
            for (var k = 0; k < ds_list_size(roottrack.tree_list); k++)
            {
                var child = roottrack.tree_list[|k]
                if (child.rig_mode_role = 4 && child.rig_index = channel)
                {
                    live = child
                    break
                }
            }
            if (live != null)
            {
                rig_property_draw(roottrack, live, true)
                continue
            }
        }
        if (channel = -2)
        {
            var blinkbone = rig_find_bone(roottrack, "Left Eye Blink")
            if (blinkbone != null)
            {
                language_english_map[?key] = "[Key] " + blender_ice_label(i, -1)
                tab_control_togglebutton(3)
                for (var lash = 0; lash < 5; lash++)
                    togglebutton_add("iclash" + string(lash), null, lash, round(blinkbone.value[e_value.POS_Z]) = lash, action_ice_lash, Z, rig_face_lash_name(lash))
                draw_togglebutton(key, dx, dy)
                tab_next()
                continue
            }
        }
        var hasvalue = blender_ice_option(roottrack, i, 4)
        var currentval = blender_ice_option(roottrack, i, 5)
        var caption = blender_ice_label(i, -1)
        language_english_map[?key] = hasvalue ? caption : caption + " (" + text_get("icfromfile") + ")"
        if (choices = 0)
        {
            while (array_length(panel.ice_boxes) <= i)
                array_push(panel.ice_boxes, new_textbox_ndecimals())
            panel.ice_option = i
            tab_control_meter()
            draw_meter(key, dx, dy, dw, currentval, blender_ice_option(roottrack, i, 2), blender_ice_option(roottrack, i, 3), 0, 0.05, panel.ice_boxes[i], action_ice_amount)
        }
        else if (choices = 2 && hasvalue)
        {
            tab_control_switch()
            if (draw_switch(key, dx, dy, currentval > 0, null))
                blender_ice_edit(roottrack, i, currentval > 0 ? 0 : 1, false)
        }
        else
        {
            tab_control_togglebutton(choices > 3 ? ceil(choices / 2) : 1)
            for (var j = 0; j < choices; j++)
                togglebutton_add(key + "/" + string(j), null, [i,j], hasvalue && currentval = j, action_ice_option, X, blender_ice_label(i,j))
            draw_togglebutton(key, dx, dy)
        }
        tab_next()
    }
}

function tab_frame_editor_ice_cube()
{
	if (tl_edit = null || frame_inline_target != null)
		return 0
	var roottrack = rig_root_for(tl_edit)
	if (roottrack = null)
		return 0
	var page = tab.ice_panel.ice_page
	tab_control(ui_large_height)
	togglebutton_columns = 4
	togglebutton_add("icworkflow", null, 0, page = 0, action_ice_page)
	togglebutton_add("icface", null, 1, page = 1, action_ice_page)
	togglebutton_add("icstyle", null, 2, page = 2, action_ice_page)
	togglebutton_add("icsettings", null, 3, page = 3, action_ice_page)
	draw_togglebutton("icpages", dx, dy, true, false)
	tab_next()
	if (page = 0)
		ice_workflow(roottrack)
	else if (page = 1)
		tab_frame_editor_face()
	else if (page = 2)
		ice_style(roottrack)
	else
		ice_settings(roottrack)
}

function tab_frame_editor_face()
{
	var roottrack = rig_root_for(tl_edit)
	var bone
	if (ice_section("icpresets"))
	{
		tab_control(ui_large_height * 3)
		togglebutton_add("icneutral", null, 0, false, action_rig_face_preset)
		togglebutton_add("icangry", null, 1, false, action_rig_face_preset)
		togglebutton_add("ichappy", null, 2, false, action_rig_face_preset)
		togglebutton_add("icsurprised", null, 3, false, action_rig_face_preset)
		togglebutton_add("icsad", null, 4, false, action_rig_face_preset)
		draw_togglebutton("icpresetbuttons", dx, dy, true, false)
		tab_next()
	}
	if (ice_section("iceyes"))
	{
		bone = rig_find_bone(roottrack, "Eyes")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("iclookx", dx, dy, dw, bone.value[e_value.POS_X], -2, 2, 0, 0.1, tab.ice_panel.tbx_iclookx, action_ice_lookx)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Eyes")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("iclooky", dx, dy, dw, bone.value[e_value.POS_Y], -2, 2, 0, 0.1, tab.ice_panel.tbx_iclooky, action_ice_looky)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Left Eye Blink")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfaceblink_left", dx, dy, dw, -bone.value[e_value.POS_Y], -3.2, 3.2, 0, 0.1, tab.ice_panel.tbx_face_blink_left, action_rig_face_blink_left)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Right Eye Blink")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfaceblink_right", dx, dy, dw, -bone.value[e_value.POS_Y], -3.2, 3.2, 0, 0.1, tab.ice_panel.tbx_face_blink_right, action_rig_face_blink_right)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Eyelid Upper Control")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("icupperlid", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_icupperlid, action_ice_upperlid)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Eyelid Lower Control")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("iclowerlid", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_iclowerlid, action_ice_lowerlid)
			tab_next()
		}
	}
	if (ice_section("icbrows"))
	{
		bone = rig_find_bone(roottrack, "Eyebrows")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacebrow_height", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_face_brow_height, action_rig_face_brow_height)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Left Eyebrow")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacebrow_left", dx, dy, dw, -bone.value[e_value.ROT_Z], -30, 30, 0, 0.1, tab.ice_panel.tbx_face_brow_left, action_rig_face_brow_left)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Right Eyebrow")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacebrow_right", dx, dy, dw, bone.value[e_value.ROT_Z], -30, 30, 0, 0.1, tab.ice_panel.tbx_face_brow_right, action_rig_face_brow_right)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Left Eyebrow Bend")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("icbendleft", dx, dy, dw, bone.value[e_value.POS_Y], -1.92, 1.92, 0, 0.1, tab.ice_panel.tbx_icbendleft, action_ice_bendleft)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Right Eyebrow Bend")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("icbendright", dx, dy, dw, bone.value[e_value.POS_Y], -1.92, 1.92, 0, 0.1, tab.ice_panel.tbx_icbendright, action_ice_bendright)
			tab_next()
		}
	}
	if (ice_section("icmouth"))
	{
		bone = rig_find_bone(roottrack, "Mouth Control")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacemouth_open", dx, dy, dw, bone.value[e_value.POS_Y], -4.8, 3.2, 0, 0.1, tab.ice_panel.tbx_face_mouth_open, action_rig_face_mouth_open)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Mouth Control")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacemouth_wide", dx, dy, dw, bone.value[e_value.POS_X], -6.4, 6.4, 0, 0.1, tab.ice_panel.tbx_face_mouth_wide, action_rig_face_mouth_wide)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Mouth Left")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacecorner_left", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_face_corner_left, action_rig_face_corner_left)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Mouth Right")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfacecorner_right", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_face_corner_right, action_rig_face_corner_right)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Teeth Upper M")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfaceteeth_upper", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_face_teeth_upper, action_rig_face_teeth_upper)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Teeth Lower M")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("rigfaceteeth_lower", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_face_teeth_lower, action_rig_face_teeth_lower)
			tab_next()
		}
		bone = rig_find_bone(roottrack, "Tongue Bendy Tail")
		if (bone != null)
		{
			tab_control_meter()
			draw_meter("ictongue", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.ice_panel.tbx_ictongue, action_ice_tongue)
			tab_next()
		}
	}
}


/// Custom properties of Blender rigs. Each one is a track of its own, whose
/// horizontal position is the value
function rig_has_properties(track)
{
	if (track.rig_mode_role = 4)
		return true
	for (var i = 0; i < ds_list_size(track.tree_list); i++)
		if (track.tree_list[|i].rig_index >= 0 && rig_has_properties(track.tree_list[|i]))
			return true
	return false
}

function rig_property_set(track, value, add)
{
	axis_edit = X
	frame_editor_inline_begin(tl_edit, track)
	tl_value_set_start(rig_property_set, true)
	tl_value_set(e_value.POS_X, value, add)
	tl_value_set_done()
	frame_editor_inline_end()
}

function action_rig_property(value, add)
{
	rig_property_set(app.frame_editor.rig_panel.property_track, value, add)
}

function rig_property_draw(roottrack, track, marked = false)
{
	var panel = tab.rig_panel;
	var value, low, high, step;
	value = track.value[e_value.POS_X]
	low = blender_property(roottrack, track.rig_index, 0)
	high = blender_property(roottrack, track.rig_index, 1)
	step = blender_property(roottrack, track.rig_index, 3)

	// The names come from the rig and have no translation
	var key = "rigproperty" + string(track.save_id);
	language_english_map[?key] = marked ? "[Key] " + track.name : track.name
	if (step = 1 && low = 0 && high = 1)
	{
		tab_control_switch()
		if (draw_switch(key, dx, dy, value >= 0.5, null))
			rig_property_set(track, value >= 0.5 ? 0 : 1, false)
		tab_next()
		return 0
	}
	while (array_length(panel.property_textboxes) <= panel.property_index)
		array_push(panel.property_textboxes, new_textbox_ndecimals())
	panel.property_track = track
	tab_control_meter()
	draw_meter(key, dx, dy, dw, value, low, high, blender_property(roottrack, track.rig_index, 2), step, panel.property_textboxes[panel.property_index], action_rig_property)
	tab_next()
	panel.property_index++
}

// Draw the properties below a track, either those of the selected bone or the others
function rig_properties_draw(roottrack, track, own)
{
	for (var i = 0; i < ds_list_size(track.tree_list); i++)
	{
		var child = track.tree_list[|i];
		if (child.rig_index < 0)
			continue
		if (child.rig_mode_role = 4)
		{
			if (own = (track = tl_edit || child = tl_edit))
				rig_property_draw(roottrack, child)
		}
		else
			rig_properties_draw(roottrack, child, own)
	}
}

function tab_frame_editor_rig()
{
	if (tl_edit = null || frame_inline_target != null)
		return 0
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null || !blender_begin(roottrack, roottrack.rig_skin, roottrack.rig_metadata))
		return 0
	tab.rig_panel.property_index = 0
	rig_properties_draw(roottrack, roottrack, true)
	if (ice_section("rigpropertiesother"))
		rig_properties_draw(roottrack, roottrack, false)
}

function tab_frame_editor_transform()
{
	dy -= 8
	
	if (tl_edit.rig_index >= -1 && frame_inline_target = null && !tab.ice_panel.enabled)
	{
		dy += 24
		if (tl_edit.rig_index >= 0)
			draw_button_text("Reset bones", dx, dy, action_rig_reset, false)
		draw_button_text("Reset rig", dx + dw / 2, dy, action_rig_reset, true)
		var rigowner = rig_root_for(tl_edit);
        if (tl_edit.rig_tool > 0 && rigowner != null)
        {
            dy += 24
            draw_button_text(rigowner.rig_details ? "Controls: All" : "Controls: Basic", dx, dy, action_rig_details, false)
        }
        if (tl_edit.rig_tool > 0 && tl_edit.name = "Body")
        {
            for (var childindex = 0; childindex < ds_list_size(tl_edit.tree_list); childindex++)
            {
                var bendtrack = tl_edit.tree_list[|childindex];
                if (bendtrack.name = "Body Top Bend" && !bendtrack.lock && !bendtrack.hide)
                {
                    dy += 24
                    draw_button_text("Bend torso", dx, dy, action_tl_select_single, bendtrack)
                    break
                }
            }
        }
		var mode_track = tl_edit;
		if (tl_edit.rig_mode_target != "")
			mode_track = save_id_find(tl_edit.rig_mode_target)
		if (mode_track != null && mode_track != noone && mode_track.rig_solver >= 0)
		{
			dy += 24
			var limb_ik = rig_limb_uses_ik(mode_track)
			var modename = limb_ik ? "IK (switch to FK)" : "FK (switch to IK)"
			draw_button_text("Limb mode: " + modename, dx, dy, action_rig_mode, limb_ik ? 1 : 2)
			dy += 24
			var stretchname = mode_track.rig_stretch < 0 ? "Auto" : (mode_track.rig_stretch ? "On" : "Off")
			draw_button_text("IK stretch: " + stretchname, dx, dy, action_rig_stretch, 0)
		}
		dy += 6
	}

	// Position
	var taby = dy;
	microani_set("tab/position", null, false, false, false)
	tab_frame_editor_position()
	microani_set("tab/position", null, false, false, false)
	microani_update(app_mouse_box(dx, taby, dw, dy - taby) && content_mouseon, false, false)
	
	// Rotation
	taby = dy
	microani_set("tab/rotation", null, false, false, false)
	tab_frame_editor_rotation()
	microani_set("tab/rotation", null, false, false, false)
	microani_update(app_mouse_box(dx, taby, dw, dy - taby) && content_mouseon, false, false)
	
	// Scale
	taby = dy
	microani_set("tab/scale", null, false, false, false)
	tab_frame_editor_scale()
	microani_set("tab/scale", null, false, false, false)
	microani_update(app_mouse_box(dx, taby, dw, dy - taby) && content_mouseon, false, false)
	
	// Bend
	taby = dy
	microani_set("tab/bend", null, false, false, false)
	tab_frame_editor_bend()
	microani_set("tab/bend", null, false, false, false)
	microani_update(app_mouse_box(dx, taby, dw, dy - taby) && content_mouseon, false, false)
	
	// Path point settings
	tab_frame_editor_path_point()
}

