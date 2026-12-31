function tab_timeline_editor_hierarchy()
{
	tab_control_switch()
	draw_button_collapse("physics/object", collapse_map[?"physics/object"], null, true, "physics/object")
	tab_next()
	if (collapse_map[?"physics/object"])
	{
		tab_collapse_start()
		tab_control(20)
		var ph_caption = text_get(physics_status(tl_edit));
		if (tl_edit.ph_apply)
		{
			var rot_peak = max(abs(tl_edit.ph_offset[0]), max(abs(tl_edit.ph_offset[1]), abs(tl_edit.ph_offset[2])));
			var bend_peak = max(abs(tl_edit.ph_offset[3]), max(abs(tl_edit.ph_offset[4]), abs(tl_edit.ph_offset[5])));
			ph_caption += "   R " + string(round(rot_peak * 10) / 10) + "°   B " + string(round(bend_peak * 10) / 10) + "°"
		}
		draw_label(ph_caption, dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
		tab_next()
		tab_control_togglebutton()
		togglebutton_add("physics/mode0", null, 0, tl_edit.ph_params[0] = 0, action_ph_mode)
		togglebutton_add("physics/mode1", null, 1, tl_edit.ph_params[0] = 1, action_ph_mode)
		draw_togglebutton("physics/mode", dx, dy)
		tab_next()
		tab_control_togglebutton()
		togglebutton_add("physics/mode2", null, 2, tl_edit.ph_params[0] = 2, action_ph_mode)
		togglebutton_add("physics/mode3", null, 3, tl_edit.ph_params[0] = 3, action_ph_mode)
		draw_togglebutton("physics/mode", dx, dy)
		tab_next()
		if (tl_edit.ph_mode > 0)
		{
		tab_control_switch()
		draw_switch("physics/pendulum", dx, dy, tl_edit.ph_params[19], action_ph_pendulum)
		tab_next()
		tab_control_dragger()
		draw_dragger("physics/gravity", dx, dy, dragger_width, tl_edit.ph_params[20], 1, 0, 200, 0, 1, tab.hierarchy.tbx_ph_gravity, action_ph_gravity)
		tab_next()
			tab_control_dragger()
			draw_dragger("physics/smooth", dx, dy, dragger_width, tl_edit.ph_params[37], 1, 0, 200, 35, 1, tab.hierarchy.tbx_ph_smooth, action_ph_smooth)
			tab_next()
		if (tl_edit.type = e_tl_type.MODEL_PART)
		{
			tab_control_switch()
			draw_switch("physics/body", dx, dy, tl_edit.ph_params[21], action_ph_body)
			tab_next()
			tab_control_switch()
			draw_switch("physics/springs", dx, dy, tl_edit.ph_params[22], action_ph_springs)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/radius", dx, dy, dragger_width, tl_edit.ph_params[36], 1, 10, 200, 90, 1, tab.hierarchy.tbx_ph_radius, action_ph_radius)
			tab_next()
		}
		tab_control_togglebutton()
		togglebutton_add("physics/preset0", null, 0, tl_edit.ph_params[1] = 0, action_ph_preset)
		togglebutton_add("physics/preset1", null, 1, tl_edit.ph_params[1] = 1, action_ph_preset)
		draw_togglebutton("physics/preset", dx, dy)
		tab_next()
		tab_control_togglebutton()
		togglebutton_add("physics/preset2", null, 2, tl_edit.ph_params[1] = 2, action_ph_preset)
		togglebutton_add("physics/preset3", null, 3, tl_edit.ph_params[1] = 3, action_ph_preset)
		draw_togglebutton("physics/preset", dx, dy)
		tab_next()
		tab_control_togglebutton()
		togglebutton_add("physics/preset4", null, 4, tl_edit.ph_params[1] = 4, action_ph_preset)
		togglebutton_add("physics/preset5", null, 5, tl_edit.ph_params[1] = 5, action_ph_preset)
		draw_togglebutton("physics/preset", dx, dy)
		tab_next()
		tab_control_togglebutton()
		togglebutton_add("physics/preset6", null, 6, tl_edit.ph_params[1] = 6, action_ph_preset)
		togglebutton_add("physics/preset7", null, 7, tl_edit.ph_params[1] = 7, action_ph_preset)
		draw_togglebutton("physics/preset", dx, dy)
		tab_next()
			tab_control_dragger()
			draw_dragger("physics/strength", dx, dy, dragger_width, tl_edit.ph_params[2], 1, 0, 200, 100, 1, tab.hierarchy.tbx_ph_strength, action_ph_strength)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/stiff", dx, dy, dragger_width, tl_edit.ph_params[3], 1, 1, 600, 90, 1, tab.hierarchy.tbx_ph_stiff, action_ph_stiff)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/damp", dx, dy, dragger_width, tl_edit.ph_params[4], 1, 0, 80, 12, 1, tab.hierarchy.tbx_ph_damp, action_ph_damp)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/inertia", dx, dy, dragger_width, tl_edit.ph_params[5], 1, 0, 200, 80, 1, tab.hierarchy.tbx_ph_inertia, action_ph_inertia)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/speed", dx, dy, dragger_width, tl_edit.ph_params[6], 1, 5, 400, 100, 1, tab.hierarchy.tbx_ph_speed, action_ph_speed)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/over", dx, dy, dragger_width, tl_edit.ph_params[7], 1, 0, 200, 25, 1, tab.hierarchy.tbx_ph_over, action_ph_over)
			tab_next()
			tab_control_dragger()
			draw_dragger("physics/influence", dx, dy, dragger_width, tl_edit.ph_params[8], 1, 0, 100, 75, 1, tab.hierarchy.tbx_ph_influence, action_ph_influence)
			tab_next()
			tab_control_switch()
			draw_switch("physics/axislimits", dx, dy, tl_edit.ph_params[23], action_ph_axislimits)
			tab_next()
			if (!tl_edit.ph_params[23] && tl_edit.ph_mode != 2)
			{
			tab_control_dragger()
			draw_dragger("physics/rotmax", dx, dy, dragger_width, tl_edit.ph_params[9], 1, 0, 180, 25, 1, tab.hierarchy.tbx_ph_rotmax, action_ph_rotmax)
			tab_next()
			}
			if (!tl_edit.ph_params[23] && tl_edit.ph_mode != 1)
			{
			tab_control_dragger()
			draw_dragger("physics/bendmax", dx, dy, dragger_width, tl_edit.ph_params[10], 1, 0, 180, 30, 1, tab.hierarchy.tbx_ph_bendmax, action_ph_bendmax)
			tab_next()
			}
			if (tl_edit.ph_mode != 1)
			{
			tab_control_dragger()
			draw_dragger("physics/delay", dx, dy, dragger_width, tl_edit.ph_params[11], 1, 0, 1000, 65, 1, tab.hierarchy.tbx_ph_delay, action_ph_delay)
			tab_next()
			}
			if (tl_edit.ph_mode != 1)
			{
			tab_control_dragger()
			draw_dragger("physics/bendweight", dx, dy, dragger_width, tl_edit.ph_params[12], 1, 0, 100, 70, 1, tab.hierarchy.tbx_ph_bendweight, action_ph_bendweight)
			tab_next()
			}
			if (tl_edit.ph_mode != 2)
			{
			tab_control_switch()
			draw_switch("physics/rx", dx, dy, tl_edit.ph_params[13], action_ph_rx)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[13])
			{
				tab_control_dragger()
				draw_dragger("physics/rxmin", dx, dy, dragger_width, tl_edit.ph_params[24], 1, -180, 0, -90, 1, tab.hierarchy.tbx_ph_rxmin, action_ph_rxmin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[13])
			{
				tab_control_dragger()
				draw_dragger("physics/rxmax", dx, dy, dragger_width, tl_edit.ph_params[25], 1, 0, 180, 90, 1, tab.hierarchy.tbx_ph_rxmax, action_ph_rxmax)
				tab_next()
			}
			}
			}
			if (tl_edit.ph_mode != 2)
			{
			tab_control_switch()
			draw_switch((setting_z_is_up ? "physics/ry" : "physics/rz"), dx, dy, tl_edit.ph_params[14], action_ph_ry)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[14])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/rymin" : "physics/rzmin"), dx, dy, dragger_width, tl_edit.ph_params[26], 1, -180, 0, -90, 1, tab.hierarchy.tbx_ph_rymin, action_ph_rymin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[14])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/rymax" : "physics/rzmax"), dx, dy, dragger_width, tl_edit.ph_params[27], 1, 0, 180, 90, 1, tab.hierarchy.tbx_ph_rymax, action_ph_rymax)
				tab_next()
			}
			}
			}
			if (tl_edit.ph_mode != 2)
			{
			tab_control_switch()
			draw_switch((setting_z_is_up ? "physics/rz" : "physics/ry"), dx, dy, tl_edit.ph_params[15], action_ph_rz)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[15])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/rzmin" : "physics/rymin"), dx, dy, dragger_width, tl_edit.ph_params[28], 1, -180, 0, -90, 1, tab.hierarchy.tbx_ph_rzmin, action_ph_rzmin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[15])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/rzmax" : "physics/rymax"), dx, dy, dragger_width, tl_edit.ph_params[29], 1, 0, 180, 90, 1, tab.hierarchy.tbx_ph_rzmax, action_ph_rzmax)
				tab_next()
			}
			}
			}
			if (tl_edit.ph_mode != 1)
			{
			tab_control_switch()
			draw_switch("physics/bx", dx, dy, tl_edit.ph_params[16], action_ph_bx)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[16])
			{
				tab_control_dragger()
				draw_dragger("physics/bxmin", dx, dy, dragger_width, tl_edit.ph_params[30], 1, -180, 0, -50, 1, tab.hierarchy.tbx_ph_bxmin, action_ph_bxmin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[16])
			{
				tab_control_dragger()
				draw_dragger("physics/bxmax", dx, dy, dragger_width, tl_edit.ph_params[31], 1, 0, 180, 50, 1, tab.hierarchy.tbx_ph_bxmax, action_ph_bxmax)
				tab_next()
			}
			}
			}
			if (tl_edit.ph_mode != 1)
			{
			tab_control_switch()
			draw_switch((setting_z_is_up ? "physics/by" : "physics/bz"), dx, dy, tl_edit.ph_params[17], action_ph_by)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[17])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/bymin" : "physics/bzmin"), dx, dy, dragger_width, tl_edit.ph_params[32], 1, -180, 0, -50, 1, tab.hierarchy.tbx_ph_bymin, action_ph_bymin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[17])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/bymax" : "physics/bzmax"), dx, dy, dragger_width, tl_edit.ph_params[33], 1, 0, 180, 50, 1, tab.hierarchy.tbx_ph_bymax, action_ph_bymax)
				tab_next()
			}
			}
			}
			if (tl_edit.ph_mode != 1)
			{
			tab_control_switch()
			draw_switch((setting_z_is_up ? "physics/bz" : "physics/by"), dx, dy, tl_edit.ph_params[18], action_ph_bz)
			tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[18])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/bzmin" : "physics/bymin"), dx, dy, dragger_width, tl_edit.ph_params[34], 1, -180, 0, -50, 1, tab.hierarchy.tbx_ph_bzmin, action_ph_bzmin)
				tab_next()
			if (tl_edit.ph_params[23] && tl_edit.ph_params[18])
			{
				tab_control_dragger()
				draw_dragger((setting_z_is_up ? "physics/bzmax" : "physics/bymax"), dx, dy, dragger_width, tl_edit.ph_params[35], 1, 0, 180, 50, 1, tab.hierarchy.tbx_ph_bzmax, action_ph_bzmax)
				tab_next()
			}
			}
			}
		}
		tab_control(24)
		if (draw_button_label("physics/preview", dx, dy, dw))
			ph_request = 8
		tab_next()
		tab_control(24)
		if (draw_button_label("physics/reset", dx, dy, dw))
			ph_request = 9
		tab_next()
		tab_control(24)
		if (draw_button_label("physics/rebake", dx, dy, dw))
			ph_request = 5
		tab_next()
		tab_control(24)
		if (draw_button_label("physics/clear", dx, dy, dw))
			ph_request = 3
		tab_next()
		tab_collapse_end()
	}

	var par = tl_edit.parent;
	
	if (par = timeline_move_obj)
		par = tl_edit.move_parent
	
	// Parent
	if (par = app)
		content_text = text_get("timeline/none")
	else
		content_text = string_remove_newline(par.display_name)
		
	tab_control_menu()
	draw_button_menu("timeline_editor/parent", e_menu.TIMELINE, dx, dy, dw, 24, par, content_text, action_tl_parent, tl_edit.part_of != null || tl_edit.type = e_tl_type.MODIFIER)
	tab_next()
		
	if (!tl_edit.value_type[e_value_type.HIERARCHY])
		return 0
		
	// Lock to bended half
	if (par != app && par.type = e_tl_type.MODEL_PART && par.model_part != null && par.model_part.bend_part != null)
	{
		var partname = [ "right", "left", "front", "back", "upper", "lower" ];
		tab_control_switch()
		draw_switch("timeline_editor/lock_bend_" + partname[par.model_part.bend_part], dx, dy, tl_edit.lock_bend, action_tl_lock_bend, "", tl_edit.part_of != null)
		tab_next()
	}

	// Inherit settings (Advanced)
	if (par != app && setting_advanced_mode)
	{
		tab_control_switch()
		draw_button_collapse("timeline_editor/inherit", collapse_map[?"timeline_editor/inherit"], null, true, "timeline_editor/inherit")
		tab_next()
	}

	if (par != app && setting_advanced_mode && collapse_map[?"timeline_editor/inherit"])
	{
		tab_collapse_start()

		if (tl_edit.value_type[e_value_type.TRANSFORM])
		{
			tab_control(16)
			draw_label(text_get("timeline_editor/inherit/transform"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
			tab_next()
		}
		
		tab_set_columns(true, floor(content_width/150))
		
		// Position
		if (tl_edit.value_type[e_value_type.TRANSFORM_POS])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/position", dx, dy, tl_edit.inherit_position, action_tl_inherit_position)
			tab_next()
		}
		
		// Rotation
		if (tl_edit.value_type[e_value_type.TRANSFORM_ROT])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/rotation", dx, dy, tl_edit.inherit_rotation, action_tl_inherit_rotation)
			tab_next()
		}
		
		// Scale
		if (tl_edit.value_type[e_value_type.TRANSFORM_SCA])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/scale", dx, dy, tl_edit.inherit_scale, action_tl_inherit_scale)
			tab_next()
		}
		
		// Bend
		if (tl_edit.value_type[e_value_type.TRANSFORM_BEND])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/bend", dx, dy, tl_edit.inherit_bend, action_tl_inherit_bend)
			tab_next()
		}
		
		// Rotation point
		if (tl_edit.value_type[e_value_type.ROT_POINT])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/rot_point", dx, dy, tl_edit.inherit_rot_point, action_tl_inherit_rot_point)
			tab_next()
		}
		
		// Pose
		if ((tl_edit.type = e_tl_type.CHARACTER || tl_edit.type = e_tl_type.EQUIPMENT || tl_edit.type = e_tl_type.SPECIAL_BLOCK || tl_edit.type = e_tl_type.MODEL) &&
			(par.type = e_tl_type.CHARACTER || par.type = e_tl_type.EQUIPMENT || par.type = e_tl_type.SPECIAL_BLOCK || par.type = e_tl_type.MODEL))
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/pose", dx, dy, tl_edit.inherit_pose, action_tl_inherit_pose, "timeline_editor/inherit/pose_tip")
			tab_next()
		}
			
		tab_set_columns(false)
		
		tab_control(16)
		draw_label(text_get("timeline_editor/inherit/material"), dx, dy + 8, fa_left, fa_middle, c_text_tertiary, a_text_tertiary, font_subheading)
		tab_next()
		tab_set_columns(true, floor(content_width/150))
		
		// Color
		if (tl_edit.value_type[e_value_type.MATERIAL_COLOR])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/opacity", dx, dy, tl_edit.inherit_alpha, action_tl_inherit_alpha)
			tab_next()
			
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/color", dx, dy, tl_edit.inherit_color, action_tl_inherit_color)
			tab_next()
		}
		
		// Glow color
		if (tl_edit.value_type[e_value_type.MATERIAL] && !tl_edit.value_type[e_value_type.CAMERA])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/glow_color", dx, dy, tl_edit.inherit_glow_color, action_tl_inherit_glow_color)
			tab_next()
		}
		
		// Texture
		if (tl_edit.value_type[e_value_type.MATERIAL_TEXTURE])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/texture", dx, dy, tl_edit.inherit_texture, action_tl_inherit_texture)
			tab_next()
		}
		
		// Visibility
		tab_control_checkbox()
		draw_checkbox("timeline_editor/inherit/visibility", dx, dy, tl_edit.inherit_visibility, action_tl_inherit_visibility)
		tab_next()
		
		// Surface
		if (tl_edit.value_type[e_value_type.MATERIAL])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/surface", dx, dy, tl_edit.inherit_surface, action_tl_inherit_surface)
			tab_next()
		}
		
		// Subsurface
		if (tl_edit.value_type[e_value_type.MATERIAL])
		{
			tab_control_checkbox()
			draw_checkbox("timeline_editor/inherit/subsurface", dx, dy, tl_edit.inherit_subsurface, action_tl_inherit_subsurface)
			tab_next()
		}
		
		// Select
		tab_control_checkbox()
		draw_checkbox("timeline_editor/inherit/select", dx, dy, tl_edit.inherit_select, action_tl_inherit_select)
		tab_next()
			
		tab_set_columns(false)

		tab_collapse_end()
	}
}
