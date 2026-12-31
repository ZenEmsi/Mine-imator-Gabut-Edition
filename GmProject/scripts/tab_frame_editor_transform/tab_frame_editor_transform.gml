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

