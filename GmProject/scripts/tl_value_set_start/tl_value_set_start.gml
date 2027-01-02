function rig_reset_target(track, roottrack, rigbones)
{
	if (rigbones != null)
		return ds_map_exists(rigbones, track.id)
	// Properties keep their value, a pose without them is still at rest
	if (track.rig_mode_role = 4)
		return false
	if (roottrack = 0)
		return track.rig_index >= 0 && track.selected
	return track.rig_index >= -1 && rig_root_for(track) = roottrack
}

function tl_value_set_start(script, combine, refreshscene = true, rigroot = -2, rigbones = null)
{
	with (app)
	{
		action_tl_play_break()
		timeline_marker = round(timeline_marker)
	}
	
	// Used only in here
	with (obj_keyframe)
	{
		edit = rigroot = -2 && selected && frame_inline_target = null
		created = false
	}
	
	// Add new keyframes
	with (obj_timeline)
	{
		if (!animated)
			continue
		if (rigroot != -2 ? !rig_reset_target(id, rigroot, rigbones) : ((frame_inline_target != null ? id != frame_inline_target : !selected) || (frame_inline_target = null && keyframe_select != null)))
			continue
		
		// If marker is on a keyframe, edit that, if not, add new keyframe
		if (keyframe_current && keyframe_current.position = app.timeline_marker && (rigroot != -2 || frame_inline_target != null || !keyframe_current.selected))
			keyframe_current.edit = true
		else
		{
			var newkf = tl_keyframe_add(app.timeline_marker);
			newkf.created = true
			newkf.edit = true
			combine = false
		}
	}
	
	// Register history
	history_pop(refreshscene)

	if (combine && !history_separate && history_amount > 0 &&
		history[0].par_script = script &&
		history[0].save_axis_edit = axis_edit &&
		history[0].save_camera_effect_type_edit = camera_effect_type_edit &&
		history[0].save_inline_target = save_id_get(frame_inline_target) &&
		(script != action_env_biome_color || history[0].save_biome_color_edit = biome_color_edit))
	{
		history_data = history[0]
	}
	else
	{
		history_push()
		
		history_data = new_history(tl_value_set)
		history_data.par_script = script
		
		history_data.par_set_amount = 0
		history_data.tl_set_amount = 0
		history_data.kf_add_amount = 0
		history_data.kf_set_amount = 0

		with (obj_timeline)
		{
			if (rigroot != -2 ? !rig_reset_target(id, rigroot, rigbones) : (frame_inline_target != null ? id != frame_inline_target : !selected))
				continue

			history_data.tl_set_save_id[history_data.tl_set_amount] = save_id
			history_data.tl_set_animated[history_data.tl_set_amount] = animated
			history_data.tl_set_amount++
		}
		
		with (obj_keyframe)
		{
			if (created)
			{
				history_data.kf_add_tl_save_id[history_data.kf_add_amount] = save_id_get(timeline)
				history_data.kf_add_index[history_data.kf_add_amount] = ds_list_find_index(timeline.keyframe_list, id)
				history_data.kf_add_pos[history_data.kf_add_amount] = position
				history_data.kf_add_amount++
			}
			
			if (edit)
			{
				history_data.kf_set_tl_save_id[history_data.kf_set_amount] = save_id_get(timeline)
				history_data.kf_set_index[history_data.kf_set_amount] = ds_list_find_index(timeline.keyframe_list, id)
				history_data.kf_set_created[history_data.kf_set_amount] = created
				history_data.kf_set_amount++
			}
		}
		
		history[0] = history_data
		
		//log("Action", script_get_name(script))
	}
	
	history_data.par_set_n = 0
}
