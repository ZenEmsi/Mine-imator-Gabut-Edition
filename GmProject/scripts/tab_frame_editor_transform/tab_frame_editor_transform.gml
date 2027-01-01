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

function action_rig_mode(mode)
{
	var mode_track = tl_edit;
	if (tl_edit.rig_mode_target != "")
		mode_track = save_id_find(tl_edit.rig_mode_target)
	if (mode_track = null || mode_track = noone)
		return 0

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

function action_rig_stretch(unused)
{
	var mode_track = tl_edit;
	if (tl_edit.rig_mode_target != "")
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

function action_rig_face_toggle(unused)
{
	tab.transform.show_face = !tab.transform.show_face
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

// Eye and lash styles are stored in the depth of two panel bones
function rig_face_cycle(bonename, count)
{
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null)
		return 0
	var bone = rig_find_bone(roottrack, bonename);
	if (bone = null)
		return 0
	axis_edit = Z
	rig_face_set(bonename, e_value.POS_Z, (round(bone.value[e_value.POS_Z]) + 1) mod count, false)
}

function action_rig_face_eye_style(unused)
{
	rig_face_cycle("Face Panel", 7)
}

function action_rig_face_lash_style(unused)
{
	rig_face_cycle("Left Eye Blink", 5)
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

function tab_frame_editor_face()
{
	var roottrack = rig_root_for(tl_edit);
	if (roottrack = null || rig_find_bone(roottrack, "Mouth Control") = null)
		return 0

	dy += 24
	draw_button_text(tab.transform.show_face ? "Face controls (hide)" : "Face controls (show)", dx, dy, action_rig_face_toggle, 0)
	if (!tab.transform.show_face)
		return 0

	dy += 24
	draw_button_text("Neutral", dx, dy, action_rig_face_preset, 0)
	draw_button_text("Angry", dx + dw / 3, dy, action_rig_face_preset, 1)
	draw_button_text("Happy", dx + dw * 2 / 3, dy, action_rig_face_preset, 2)
	dy += 24
	draw_button_text("Surprised", dx, dy, action_rig_face_preset, 3)
	draw_button_text("Sad", dx + dw / 3, dy, action_rig_face_preset, 4)
	var bone;
	bone = rig_find_bone(roottrack, "Face Panel")
	if (bone != null)
	{
		dy += 24
		draw_button_text("Eyes: " + rig_face_eye_name(round(bone.value[e_value.POS_Z])), dx, dy, action_rig_face_eye_style, 0)
	}
	bone = rig_find_bone(roottrack, "Left Eye Blink")
	if (bone != null)
	{
		dy += 24
		draw_button_text("Lashes: " + rig_face_lash_name(round(bone.value[e_value.POS_Z])), dx, dy, action_rig_face_lash_style, 0)
	}
	dy += 8
	bone = rig_find_bone(roottrack, "Mouth Control")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacemouth_open", dx, dy, dw, bone.value[e_value.POS_Y], -4.8, 3.2, 0, 0.1, tab.transform.tbx_face_mouth_open, action_rig_face_mouth_open)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Mouth Control")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacemouth_wide", dx, dy, dw, bone.value[e_value.POS_X], -6.4, 6.4, 0, 0.1, tab.transform.tbx_face_mouth_wide, action_rig_face_mouth_wide)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Mouth Left")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacecorner_left", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.transform.tbx_face_corner_left, action_rig_face_corner_left)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Mouth Right")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacecorner_right", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.transform.tbx_face_corner_right, action_rig_face_corner_right)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Teeth Upper M")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfaceteeth_upper", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.transform.tbx_face_teeth_upper, action_rig_face_teeth_upper)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Teeth Lower M")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfaceteeth_lower", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.transform.tbx_face_teeth_lower, action_rig_face_teeth_lower)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Left Eye Blink")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfaceblink_left", dx, dy, dw, -bone.value[e_value.POS_Y], -3.2, 3.2, 0, 0.1, tab.transform.tbx_face_blink_left, action_rig_face_blink_left)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Right Eye Blink")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfaceblink_right", dx, dy, dw, -bone.value[e_value.POS_Y], -3.2, 3.2, 0, 0.1, tab.transform.tbx_face_blink_right, action_rig_face_blink_right)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Eyebrows")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacebrow_height", dx, dy, dw, bone.value[e_value.POS_Y], -1.6, 1.6, 0, 0.1, tab.transform.tbx_face_brow_height, action_rig_face_brow_height)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Left Eyebrow")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacebrow_left", dx, dy, dw, -bone.value[e_value.ROT_Z], -30, 30, 0, 0.1, tab.transform.tbx_face_brow_left, action_rig_face_brow_left)
		tab_next()
	}
	bone = rig_find_bone(roottrack, "Right Eyebrow")
	if (bone != null)
	{
		tab_control_meter()
		draw_meter("rigfacebrow_right", dx, dy, dw, bone.value[e_value.ROT_Z], -30, 30, 0, 0.1, tab.transform.tbx_face_brow_right, action_rig_face_brow_right)
		tab_next()
	}
}

function tab_frame_editor_transform()
{
	dy -= 8
	
	if (tl_edit.rig_index >= -1 && frame_inline_target = null)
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
			var limb_ik = mode_track.rig_solver = 2 || (mode_track.rig_solver = 0 && mode_track.rig_ik_default)
			var modename = limb_ik ? "IK (switch to FK)" : "FK (switch to IK)"
			draw_button_text("Limb mode: " + modename, dx, dy, action_rig_mode, limb_ik ? 1 : 2)
			dy += 24
			var stretchname = mode_track.rig_stretch < 0 ? "Auto" : (mode_track.rig_stretch ? "On" : "Off")
			draw_button_text("IK stretch: " + stretchname, dx, dy, action_rig_stretch, 0)
		}
		tab_frame_editor_face()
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

