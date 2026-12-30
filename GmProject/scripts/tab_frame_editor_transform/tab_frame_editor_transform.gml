function rig_root_for(track)
{
	while (track != app && track.rig_index >= 0)
		track = track.parent
	if (track != app && track.rig_index = -1)
		return track
	return null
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
