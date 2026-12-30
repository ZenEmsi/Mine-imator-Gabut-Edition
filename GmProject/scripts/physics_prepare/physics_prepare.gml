// Called before animation evaluation. Replay seeks from rest at whole frames.
function physics_prepare()
{
	var destframe = timeline_marker;
	var request = ph_request;
	ph_request = 0
	var batch = null;
	if (request != 0)
	{
		batch = history_set(action_ph_keys)
		batch.ph_removal = (request = 3)
		batch.ph_records = []
	}
	if (request = 3)
	{
		with (obj_timeline)
			if (selected || (parent != app && parent.selected && parent.ph_mode = 4))
				physics_clear_keys(batch)
		physics_refresh_keys()
		ph_dirty = true
	}
	var baking = (request = 1 || request = 2);
	var playingphysics = (ph_live && timeline_playing && window_state != "export_movie" && window_state != "export_image");
	if (ph_dirty || baking || !playingphysics || destframe < ph_frame || history_resource_update)
	{
		physics_release()
		ph_dirty = false
		timeline_marker_previous = -1
	}
	ph_running = (playingphysics || baking)
	if (!ph_running)
		return 0

	var prevmarker = timeline_marker_previous;
	var targetframe = (baking ? max(ph_first, ph_last) : destframe);
	ph_replay = true
	// Starting playback from a late marker must not replay the entire project.
	var firsttick = (!baking && ph_frame < 0 ? ceil(targetframe) : floor(ph_frame) + 1);
	for (var tick = firsttick; tick < targetframe || (baking && tick = targetframe); tick++)
	{
		physics_unpose()
		timeline_marker = tick
		timeline_marker_previous = tick - 1
		app_update_animate(true)
		if (baking && tick >= ph_first && ((tick - ph_first) mod ph_stride = 0 || tick = targetframe))
			with (obj_timeline)
				if (ph_apply && (request = 2 || selected || (ph_owner != null && ph_owner.selected)))
					physics_sample(tick)
	}
	ph_replay = false
	timeline_marker = destframe
	timeline_marker_previous = prevmarker
	if (baking)
	{
		with (obj_timeline)
			physics_write_keys(batch)
		physics_release()
		physics_refresh_keys()
		timeline_marker_previous = -1
		return 0
	}
	if (ph_frame != destframe || timeline_marker_previous != destframe)
	{
		physics_unpose()
		if (timeline_marker_previous = destframe)
			timeline_marker_previous = -1
	}
}

function physics_unpose()
{
	with (obj_timeline)
		if (ph_apply)
		{
			ph_apply = false
			update_matrix = true
			if (ph_owner != null && instance_exists(ph_owner))
				ph_owner.path_update = true
		}
}

function physics_release()
{
	physics_unpose()
	with (obj_timeline)
	{
		ph_handle = 0
		ph_owner = null
		ph_nodes = []
		ph_samples = []
		if (ph_mesh != null)
		{
			vbuffer_destroy(ph_mesh)
			ph_mesh = null
		}
	}
	gabut_jolt(0, 0, 0, 0, 0, 0, 0, 0, 0)
	ph_running = false
	ph_frame = -1
}

function physics_position(handle)
{
	return point3D(gabut_jolt(5, handle, 0, 0, 0, 0, 0, 0, 0), gabut_jolt(5, handle, 1, 0, 0, 0, 0, 0, 0), gabut_jolt(5, handle, 2, 0, 0, 0, 0, 0, 0))
}

function physics_axes(mat)
{
	gabut_jolt(2, mat[0], mat[1], mat[2], mat[4], mat[5], mat[6], 0, 0)
}

function physics_create_scene()
{
	gabut_jolt(0, ph_gravity, 1, 0, 0, 0, 0, 0, 0)
	if (ph_floor_on)
	{
		gabut_jolt(1, 160000, 160000, 16, 1, 0.6, 0, 0, 0)
		gabut_jolt(3, 0, 0, ph_ground - 16, 0, 0, 0, 0, 0)
	}
	with (obj_timeline)
	{
		if (ph_mode = 0 || ph_has_bake || type = e_tl_type.PATH_POINT)
			continue
		if (ph_mode = 2 && type = e_tl_type.MODEL_PART)
		{
			// A small probe below the animated pivot. Sibling probes share the
			// non-self-colliding layer used by rope and fabric.
			ph_reach = max(0.25, ph_sz * vec3_length(vec3(matrix[8], matrix[9], matrix[10])));
			var tippos = physics_spring_tip();
			gabut_jolt(1, min(0.25, ph_reach * 0.1), 0.25, 0.25, ph_mass, ph_friction, ph_bounce, ph_damping, 0)
			ph_handle = gabut_jolt(3, tippos[X], tippos[Y], tippos[Z], 1, 1, 1, 0, 0)
		}
		else if (ph_mode <= 3)
		{
			var scalex = vec3_length(vec3(matrix[0], matrix[1], matrix[2]));
			var scaley = vec3_length(vec3(matrix[4], matrix[5], matrix[6]));
			var scalez = vec3_length(vec3(matrix[8], matrix[9], matrix[10]));
			physics_axes(matrix_rotation)
			gabut_jolt(1, ph_sx * scalex, ph_sy * scaley, ph_sz * scalez, ph_mass, ph_friction, ph_bounce, ph_damping, 0)
			ph_handle = gabut_jolt(3, world_pos[X], world_pos[Y], world_pos[Z], (ph_mode = 1 ? ph_motion : 1), ph_shape, (ph_mode = 2 ? 1 : 0), 0, 0)
		}
		if (ph_mode = 4 && type = e_tl_type.PATH)
		{
			var chain = [];
			for (var j = 0; j < ds_list_size(tree_list); j++)
				if (tree_list[|j].type = e_tl_type.PATH_POINT)
					array_push(chain, tree_list[|j])
			gabut_jolt(1, 0.35, 0.35, 0.35, ph_mass, ph_friction, ph_bounce, ph_damping, 0)
			var lastbody = 0;
			for (var j = 0; j < array_length(chain); j++)
			{
				var node = chain[j];
				var pinned = (j = 0 || (ph_both && j = array_length(chain) - 1) || node.ph_has_bake);
				node.ph_owner = id
				node.ph_pin = pinned
				node.ph_handle = gabut_jolt(3, node.world_pos[X], node.world_pos[Y], node.world_pos[Z], pinned ? 2 : 1, 1, 1, 0, 0)
				if (lastbody > 0)
					gabut_jolt(7, lastbody, node.ph_handle, 0, 0, 0, 0, 0, 0)
				lastbody = node.ph_handle
			}
		}
		if (ph_mode = 5 && type = e_tl_type.SURFACE)
			physics_fabric(0)
	}
	with (obj_timeline)
		if (ph_mode = 3 && ph_handle > 0 && parent != app && parent.ph_handle > 0)
			gabut_jolt(7, parent.ph_handle, ph_handle, 1, world_pos[X], world_pos[Y], world_pos[Z], 0, 0)
}

function physics_tick()
{
	var dt = (timeline_marker - ph_frame) / max(1, project_tempo);
	if (ph_frame < 0)
		physics_create_scene()
	else if (dt > 0)
	{
		var breeze = 16 * ph_wind * (1 + ph_gust * sin(timeline_marker * 0.23));
		ph_wx = breeze * dcos(ph_heading)
		ph_wy = breeze * dsin(ph_heading)
		with (obj_timeline)
		{
			if (array_length(ph_nodes) > 0)
				physics_fabric(dt)
			if (ph_handle <= 0)
				continue
			if ((ph_owner != null && ph_pin) || (ph_mode = 1 && ph_motion = 2))
			{
				physics_axes(matrix_rotation)
				gabut_jolt(6, ph_handle, world_pos[X], world_pos[Y], world_pos[Z], dt, 0, 0, 0)
			}
			else if (ph_mode = 2)
			{
				var restpos = world_pos;
				if (type = e_tl_type.MODEL_PART)
					restpos = physics_spring_tip()
				var diffpos = point3D_sub(restpos, physics_position(ph_handle));
				gabut_jolt(8, ph_handle, diffpos[X], diffpos[Y], diffpos[Z], ph_spring, ph_drag, app.ph_wx, app.ph_wy)
			}
			else if (app.ph_wind > 0)
				gabut_jolt(8, ph_handle, 0, 0, 0, 0, 0, app.ph_wx, app.ph_wy)
		}
		gabut_jolt(4, dt, ph_steps, 0, 0, 0, 0, 0, 0)
	}
	ph_frame = timeline_marker
	with (obj_timeline)
		if (ph_handle > 0 && (ph_owner != null ? !ph_pin : (ph_mode != 1 || ph_motion = 1)))
		{
			ph_apply = true
			update_matrix = true
		}
	tl_update_matrix(false, false)
	with (obj_timeline)
	{
		if (ph_mode = 4 && type = e_tl_type.PATH)
			tl_update_path()
		if (array_length(ph_nodes) > 0 && !app.ph_replay)
			physics_draw_fabric()
	}
	if (array_length(project_use_path_tl_array) > 0)
		tl_update_matrix(true, false)
}

function physics_sample(tick)
{
	var samplevalues = array_copy_1d(value);
	for (var axis = 0; axis < 3; axis++)
	{
		samplevalues[e_value.POS_X + axis] = ph_local[axis]
		samplevalues[e_value.ROT_X + axis] = ph_angles[axis]
		if (ph_mode = 2 && type = e_tl_type.MODEL_PART)
			samplevalues[e_value.BEND_ANGLE_X + axis] = value[e_value.BEND_ANGLE_X + axis] + ph_bend_delta[axis]
	}
	array_push(ph_samples, [tick, samplevalues])
}

function physics_write_keys(batch)
{
	for (var j = 0; j < array_length(ph_samples); j++)
	{
		var sampledata = ph_samples[j];
		var tick = sampledata[0];
		var idx = tl_keyframe_index_after(keyframe_list, tick) - 1;
		if (idx >= 0 && keyframe_list[|idx].position = tick)
			continue
		var bakedkey = tl_keyframe_add(tick);
		bakedkey.value = sampledata[1]
		bakedkey.ph_baked = true
		physics_record(batch, bakedkey)
		ph_has_bake = true
		animated = true
		app.project_changed = true
	}
	ph_samples = []
}

function physics_clear_keys(batch)
{
	if (!ph_has_bake)
		return 0
	for (var j = ds_list_size(keyframe_list) - 1; j >= 0; j--)
	{
		var oldkey = keyframe_list[|j];
		if (oldkey.ph_baked)
		{
			physics_record(batch, oldkey)
			tl_keyframe_deselect(oldkey)
			with (oldkey)
				instance_destroy()
			app.project_changed = true
		}
	}
	keyframe_current = null
	keyframe_next = null
	keyframe_prev = null
	keyframe_value_cache_valid = false
	ph_has_bake = false
}

function physics_record(batch, entry)
{
	var snapshot = [];
	for (var v = 0; v < e_value.amount; v++)
		snapshot[v] = tl_value_get_save_id(v, entry.value[v])
	with (batch)
		array_push(ph_records, [other.save_id, entry.position, snapshot, other.animated])
}

function action_ph_keys()
{
	var records = history_data.ph_records;
	var removing = (history_data.ph_removal != history_undo);
	for (var j = array_length(records) - 1; j >= 0; j--)
	{
		var rec = records[j];
		with (save_id_find(rec[0]))
		{
			var idx = tl_keyframe_index_after(keyframe_list, rec[1]) - 1;
			var occupied = (idx >= 0 && keyframe_list[|idx].position = rec[1]);
			if (removing && occupied && keyframe_list[|idx].ph_baked)
			{
				tl_keyframe_deselect(keyframe_list[|idx])
				with (keyframe_list[|idx])
					instance_destroy()
				animated = rec[3]
			}
			if (!removing && !occupied)
			{
				var restored = tl_keyframe_add(rec[1]);
				restored.ph_baked = true
				for (var v = 0; v < e_value.amount; v++)
					restored.value[v] = tl_value_find_save_id(v, null, rec[2][v])
				animated = true
			}
			keyframe_current = null
			keyframe_prev = null
			keyframe_next = null
			keyframe_value_cache_valid = false
			update_matrix = true
		}
	}
	physics_refresh_keys()
}

function physics_refresh_keys()
{
	with (obj_timeline)
		ph_has_bake = false
	with (obj_keyframe)
		if (ph_baked)
			timeline.ph_has_bake = true
	ph_dirty = true
	timeline_marker_previous = -1
	tl_update_length()
	if (setting_timeline_hide_nonanimated)
		tl_update_list()
	app_update_tl_edit()
	project_update_counts()
}

function physics_spring_tip()
{
	return point3D(world_pos[X] - matrix_rotation[8] * ph_reach,
		world_pos[Y] - matrix_rotation[9] * ph_reach,
		world_pos[Z] - matrix_rotation[10] * ph_reach)
}
