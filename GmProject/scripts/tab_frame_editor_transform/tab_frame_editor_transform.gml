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
    if (track.rig_tool < 3)
        return false
    var ownertrack = rig_root_for(track);
    return ownertrack != null && !ownertrack.rig_details
}

function rig_mode_apply(track, targetid, useik)
{
	if (track.rig_mode_target = targetid && track.rig_mode_role > 0)
	{
		track.rig_mode_hidden = false
		if (useik != -1)
		{
			if (track.rig_mode_role = 1)
				track.rig_mode_hidden = !useik
			else if (track.rig_mode_role = 2)
				track.rig_mode_hidden = useik
		}
		track.rig_mode_gizmo_hidden = track.rig_mode_hidden
		if (track.rig_mode_role = 3 && useik != -1)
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
	tl_value_set_start(action_rig_mode, true)
	tl_value_set(e_value.RIG_MODE, mode, false)
	tl_value_set_done()
	tl_edit.rig_solver = round(tl_edit.value[e_value.RIG_MODE])
	var ownertrack = rig_root_for(tl_edit)
	if (ownertrack != null)
	{
		var useik = tl_edit.rig_solver = 2 || (tl_edit.rig_solver = 0 && tl_edit.rig_ik_default > 0)
		var blendmode = tl_edit.rig_solver = 3 || (tl_edit.rig_solver = 0 && tl_edit.rig_ik_default > 0 && tl_edit.rig_ik_default < 1)
		rig_mode_apply(ownertrack, tl_edit.save_id, blendmode ? -1 : useik)
		tl_edit.rig_solver_display = tl_edit.rig_solver
		tl_update_list()
	}
	render_world_changed()
}

function action_rig_blend(value, add)
{
	var blend = clamp(add ? tl_edit.value[e_value.RIG_BLEND] + value / 100 : value / 100, 0, 1)
	tl_value_set_start(action_rig_blend, true)
	tl_value_set(e_value.RIG_MODE, 3, false)
	tl_value_set(e_value.RIG_BLEND, blend, false)
	tl_value_set_done()
	tl_edit.rig_solver = 3
	tl_edit.rig_blend = tl_edit.value[e_value.RIG_BLEND]
	var ownertrack = rig_root_for(tl_edit)
	if (ownertrack != null)
	{
		rig_mode_apply(ownertrack, tl_edit.save_id, -1)
		tl_edit.rig_solver_display = 3
		tl_update_list()
	}
	render_world_changed()
}

function action_rig_lock(value, add)
{
	var amount = clamp(add ? tl_edit.value[e_value.RIG_LOCK] + value / 100 : value / 100, 0, 1)
	tl_value_set_start(action_rig_lock, true)
	tl_value_set(e_value.RIG_LOCK, amount, false)
	tl_value_set_done()
	tl_edit.rig_lock = tl_edit.value[e_value.RIG_LOCK]
	render_world_changed()
}

function action_rig_stretch(value, add)
{
	var amount = clamp(add ? tl_edit.value[e_value.RIG_STRETCH] + value / 100 : value / 100, 0, 1)
	tl_value_set_start(action_rig_stretch, true)
	tl_value_set(e_value.RIG_STRETCH, amount, false)
	tl_value_set_done()
	tl_edit.rig_stretch = tl_edit.value[e_value.RIG_STRETCH]
	render_world_changed()
}

function rig_parent_label(track, space)
{
	switch (space)
	{
		case 0: return "Root"
		case 1: return "Waist"
		case 2: return "Body"
		case 3: return string_pos("Arm", track.name) > 0 ? "Local" : "World"
		default: return "World"
	}
}

function action_rig_parent(space)
{
	tl_value_set_start(action_rig_parent, true)
	tl_value_set(e_value.RIG_PARENT_SPACE, space, false)
	tl_value_set_done()
	tl_edit.rig_parent_space = round(tl_edit.value[e_value.RIG_PARENT_SPACE])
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
		if (tl_edit.value_type[e_value_type.RIG])
		{
			var rigmode, rigblend, riglock, rigparent, rigstretch;
			rigmode = clamp(round(tl_edit.value[e_value.RIG_MODE]), 0, 3)
			rigblend = clamp(tl_edit.value[e_value.RIG_BLEND], 0, 1)
			riglock = clamp(tl_edit.value[e_value.RIG_LOCK], 0, 1)
			rigparent = clamp(round(tl_edit.value[e_value.RIG_PARENT_SPACE]), 0, max(0, tl_edit.rig_parent_count - 1))
			rigstretch = clamp(tl_edit.value[e_value.RIG_STRETCH], 0, 1)
			dy += 24
			var modename = rigmode = 0 ? "Auto" : (rigmode = 1 ? "FK" : (rigmode = 2 ? "IK" : "Blend"));
			draw_button_text("Limb mode: " + modename + "  (switch)", dx, dy, action_rig_mode, (rigmode + 1) mod 4)
			if (tl_edit.rig_parent_count > 0)
			{
				dy += 24
				draw_button_text("IK parent: " + rig_parent_label(tl_edit, rigparent), dx, dy, action_rig_parent,
					(rigparent + 1) mod tl_edit.rig_parent_count)
			}
			if (rigmode = 3)
			{
				dy += 24
				tab_control_meter()
				draw_meter("frame_editor/ik/blend", dx, dy, dw, round(rigblend * 1000) / 10, 0, 100, 100, 0.1, null, action_rig_blend)
				tab_next()
			}
			if (rigmode = 2 || rigmode = 3 || (rigmode = 0 && tl_edit.rig_ik_default > 0))
			{
				dy += 24
				tab_control_meter()
				draw_meter("frame_editor/ik/lock", dx, dy, dw, round(riglock * 1000) / 10, 0, 100, 100, 0.1, null, action_rig_lock)
				tab_next()
				dy += 24
				tab_control_meter()
				draw_meter("frame_editor/ik/stretch", dx, dy, dw, round(rigstretch * 1000) / 10, 0, 100, 100, 0.1, null, action_rig_stretch)
				tab_next()
			}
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

