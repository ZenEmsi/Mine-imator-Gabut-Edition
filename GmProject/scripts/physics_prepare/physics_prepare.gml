// A fixed timeline tick reads the clean pose of every target before any offset
// is applied. At fractional markers the last completed tick is held.
function physics_unpose()
{
	with (obj_timeline)
		if (ph_apply)
		{
			ph_apply = false
			update_matrix = true
		}
}

function physics_release()
{
	physics_unpose()
	with (obj_timeline)
		ph_seed = false
	ph_running = false
	ph_paused = false
	ph_frame = -1
	timeline_marker_previous = -1
}

function physics_prepare()
{
	if (window_busy = "timeline/marker")
	{
		ph_armed = false
		ph_paused = false
	}
	if (ph_check || history_resource_update)
		physics_validate()
	if (ph_request != 0)
	{
		var request = ph_request;
		ph_request = 0
		physics_manage(request)
		return 0
	}
	var exporting = (window_state = "export_movie" || window_state = "export_image");
	if (!ph_armed || !timeline_playing || exporting || ph_baked_only)
	{
		if (ph_running && (!ph_paused || ph_dirty || timeline_marker != timeline_marker_previous || exporting || ph_baked_only))
			physics_release()
		return 0
	}
	if (ph_dirty || timeline_marker < ph_frame)
	{
		physics_release()
		ph_dirty = false
	}
	if (!ph_running)
	{
		with (obj_timeline)
			if (ph_mode > 0 && !ph_has_bake)
				app.ph_running = true
		if (!ph_running)
		{
			ph_armed = false
			return 0
		}
		timeline_marker_previous = -1
	}
	if (timeline_marker = timeline_marker_previous)
		return 0
	var destframe = timeline_marker;
	var prevmarker = timeline_marker_previous;
	var firsttick = (ph_frame < 0 ? floor(destframe) : ph_frame + 1);
	ph_replay = true
	for (var tick = firsttick; tick < destframe; tick++)
	{
		physics_unpose()
		timeline_marker = tick
		timeline_marker_previous = tick - 1
		app_update_animate(true)
	}
	ph_replay = false
	timeline_marker = destframe
	timeline_marker_previous = prevmarker
	physics_unpose()
}

function physics_tick()
{
	var advance = (floor(timeline_marker) > ph_frame);
	with (obj_timeline)
	{
		if ((app.ph_baking && !ph_target) || ph_mode = 0 || ph_has_bake || type = e_tl_type.MODIFIER || !value_type[e_value_type.TRANSFORM])
			continue
		if (advance)
			physics_integrate()
		ph_apply = true
		update_matrix = true
	}
	ph_frame = floor(timeline_marker)
	tl_update_matrix(false, false)
	if (array_length(project_use_path_tl_array) > 0)
		tl_update_matrix(true, false)
}

function physics_integrate()
{
	var bendinput = vec3(value[e_value.BEND_ANGLE_X], value[e_value.BEND_ANGLE_Y], value[e_value.BEND_ANGLE_Z]);
	if (!ph_seed)
	{
		ph_position = array_create(6, 0)
		ph_velocity = array_create(6, 0)
		ph_offset = array_create(6, 0)
		ph_delay = vec3(0)
		ph_pull = vec3(0)
		if (ph_params[19])
		{
			// Inspired by Reforged's staggered ragdoll. Only count enabled
			// links, so a long static rig hierarchy adds no latency.
			ph_cursor = 0
			ph_lag = 0
			var link = parent;
			var hops = 0;
			while (link != app && link != null && instance_exists(link) && hops < 256 && ph_lag < 8)
			{
				if (link.ph_mode > 0 && link.ph_params[19])
					ph_lag += 2
				link = link.parent
				hops++
			}
			// Stable sub-frame stagger for siblings. Never use the scene RNG.
			ph_phase = 0
			for (var c = 1; c <= string_length(save_id); c++)
				ph_phase = (ph_phase * 31 + ord(string_char_at(save_id, c))) mod 97
			ph_phase /= 97
			ph_drive_history = array_create(60, 0)
		}
		ph_seed = true
	}
	else
	{
		var invbasis = matrix_inverse_ext(ph_basis);
		var delta = matrix_rotation_global(matrix_multiply(matrix_rotation, invbasis));
		var travel = point3D_mul_matrix(point3D_sub(world_pos, ph_origin), invbasis);
		// Don't turn a discontinuous loop cut into a single large impulse.
		if (app.ph_frame < 0 && (point3D_distance(world_pos, ph_origin) > 8 || max(abs(delta[X]), max(abs(delta[Y]), abs(delta[Z]))) > 45))
		{
			delta = vec3(0)
			travel = vec3(0)
			ph_lastbend = bendinput
		}
		// Convert local lift into pitch lag at the pivot. A longer lever
		// than for lateral motion keeps a jump from pinning the swing at its cap.
		delta[X] += radtodeg(arctan2(travel[Z], 20))
		delta[X] += radtodeg(arctan2(travel[Y], 8))
		delta[Y] -= radtodeg(arctan2(travel[X], 8))
		var pendulum = ph_params[19];
		if (pendulum)
			ph_cursor = (ph_cursor + 1) mod 10
		var motionfps = max(1, app.project_tempo);
		if (ph_params[20] > 0)
		{
			// Engine up is +Z even in Y-up display mode. The last rotation
			// row gives world up in the clean strand frame. Undo local pitch
			// and roll but retain yaw, so gravity never twists the strand.
			var localup = vec3(matrix_rotation[MAT_02], matrix_rotation[MAT_12], matrix_rotation[MAT_22]);
			var pitch0 = value[e_value.ROT_X];
			var roll0 = value[e_value.ROT_Y];
			var updir = point3D_mul_matrix(localup, matrix_create(vec3(0), vec3(pitch0, roll0, 0), vec3(1)));
			var yzlen = sqrt(sqr(updir[Y]) + sqr(updir[Z]));
			var pitch1 = (yzlen < 0.00001 ? pitch0 : radtodeg(arctan2(updir[Y], updir[Z])));
			var roll1 = radtodeg(arctan2(-updir[X], yzlen));
			var pullx = angle_difference_fix(pitch1, pitch0);
			var pully = angle_difference_fix(roll1, roll0);
			// The second Euler solution avoids a 180-degree flip at side tilt.
			var altx = angle_difference_fix(pitch1 + 180, pitch0);
			var alty = angle_difference_fix(180 - roll1, roll0);
			if (sqr(altx) + sqr(alty) < sqr(pullx) + sqr(pully))
			{
				pullx = altx
				pully = alty
			}
			var blendpull = 1 - power(0.6065306597, 24 / motionfps);
			ph_pull[X] = lerp(ph_pull[X], pullx * ph_params[20] * 0.01, blendpull)
			ph_pull[Y] = lerp(ph_pull[Y], pully * ph_params[20] * 0.01, blendpull)
		}
		for (var channel = 0; channel < 6; channel++)
		{
			var axis = channel mod 3;
			var bending = (channel >= 3);
			ph_offset[channel] = 0
			if (!ph_params[13 + channel] || (bending ? ph_mode = 1 : ph_mode = 2))
				continue
			if (bending && (type != e_tl_type.MODEL_PART || model_part = null || model_part.bend_part = null || !model_part.bend_axis[axis]))
				continue
			var drive = delta[axis];
			var cap = ph_params[9];
			var weight = ph_params[8] * 0.01;
			if (bending)
			{
				drive += ((bendinput[axis] - ph_lastbend[axis] + 540) mod 360) - 180
				if (model_part.bend_invert[axis])
					drive = -drive
				ph_delay[axis] = motion_axis(2, ph_delay[axis], 0, drive, motionfps, 0, 0, 0, ph_params[6] * 0.01, 0, ph_params[11] * 0.001)
				drive = ph_delay[axis]
				cap = ph_params[10]
				weight *= ph_params[12] * 0.01
			}
			// Delay the input, not the pose. The pendulum keeps its momentum
			// even after the parent stops. Ten slots cover 8 ticks + interpolation.
			if (pendulum)
			{
				var slot = channel * 10;
				ph_drive_history[slot + ph_cursor] = drive
				var recent = (ph_cursor + 10 - ph_lag) mod 10;
				var older = (recent + 9) mod 10;
				drive = lerp(ph_drive_history[slot + recent], ph_drive_history[slot + older], ph_phase)
			}
			var prevpos = ph_position[channel];
			var prevvel = ph_velocity[channel];
			var inertia = ph_params[2] * ph_params[5] * 0.0001;
			ph_position[channel] = motion_axis(pendulum ? 3 : 0, prevpos, prevvel, drive, motionfps, ph_params[3], ph_params[4], inertia, ph_params[6] * 0.01, ph_params[7] * 0.01, cap)
			ph_velocity[channel] = motion_axis(pendulum ? 4 : 1, prevpos, prevvel, drive, motionfps, ph_params[3], ph_params[4], inertia, ph_params[6] * 0.01, ph_params[7] * 0.01, cap)
			var vid = (bending ? e_value.BEND_ANGLE_X : e_value.ROT_X) + axis;
			var sag = 0;
			if (ph_params[20] > 0 && axis != Z)
			{
				// Share one angular budget between rotation and bend. Assign
				// any remaining travel to the other joint if one hits its stop.
				var rcap = (ph_mode != 2 && ph_params[13 + axis] ? ph_params[9] : 0);
				var bcap = 0;
				var bsign = 1;
				if (ph_mode != 1 && ph_params[16 + axis] && type = e_tl_type.MODEL_PART && model_part != null && model_part.bend_part != null && model_part.bend_axis[axis])
				{
					bsign = (model_part.bend_invert[axis] ? -1 : 1)
					var currentbend = value[e_value.BEND_ANGLE_X + axis];
					var room = (ph_pull[axis] * bsign >= 0 ? model_part.bend_direction_max[axis] - currentbend : currentbend - model_part.bend_direction_min[axis]);
					bcap = clamp(room, 0, ph_params[10]) * clamp(ph_params[12] * 0.01, 0, 1)
				}
				var amount = min(abs(ph_pull[axis]), rcap + bcap);
				var rpart = clamp(amount * 0.65, max(0, amount - bcap), min(amount, rcap));
				sag = sign(ph_pull[axis]) * (bending ? (amount - rpart) * bsign : rpart)
			}
			var goal = tl_value_clamp_constraint(vid, value[vid] + ph_position[channel] * weight + sag);
			if (bending)
				goal = clamp(goal, model_part.bend_direction_min[axis], model_part.bend_direction_max[axis])
			ph_offset[channel] = clamp(goal - value[vid], -cap, cap)
		}
	}
	ph_basis = matrix_copy(matrix_rotation)
	ph_basis[MAT_X] = 0
	ph_basis[MAT_Y] = 0
	ph_basis[MAT_Z] = 0
	ph_origin = point3D(world_pos[X], world_pos[Y], world_pos[Z])
	ph_lastbend = bendinput
}

function physics_status(tl)
{
	if (tl.ph_stale)
		return "physics/stale"
	if (tl.ph_has_bake)
		return "physics/done"
	if (!tl.ph_mode)
		return "physics/disabled"
	return (tl.ph_apply ? "physics/running" : "physics/ready")
}

// Only authored keys enter the source description. A user can freely edit
// generated keys without invalidating their own bake.
function physics_source()
{
	var source = "spring2:" + string(app.project_tempo) + ":" + string(app.ph_first) + ":" + string(app.ph_last) + ":" + string(app.ph_stride);
	var node = id;
	var depth = 0;
	while (node != app && node != null && instance_exists(node) && depth < 256)
	{
		source += "|" + string(node.save_id)
		for (var j = 0; j < (node.ph_params[20] ? 21 : (node.ph_params[19] ? 20 : 19)); j++)
			source += "," + string(node.ph_params[j])
		for (var k = -1; k < ds_list_size(node.keyframe_list); k++)
		{
			var arr = node.value_default;
			if (k >= 0)
			{
				var entry = node.keyframe_list[|k];
				if (entry.ph_baked)
					continue
				source += ";" + string(entry.position) + ":" + string(entry.value[e_value.TRANSITION])
				arr = entry.value
			}
			for (var v = e_value.POS_X; v <= e_value.BEND_ANGLE_Z; v++)
				source += "," + string(arr[v])
		}
		node = node.parent
		depth++
	}
	return source
}

function physics_validate()
{
	ph_check = false
	with (obj_timeline)
	{
		var previous = ph_stale;
		ph_stale = (ph_has_bake && ph_signature != "" && ph_signature != physics_source())
		if (previous != ph_stale)
		{
			keyframe_value_cache_valid = false
			update_matrix = true
			app.timeline_marker_previous = -1
		}
	}
}

function physics_manage(request)
{
	action_tl_play_break()
	physics_release()
	if (request = 8 || request = 10)
	{
		action_tl_play()
		ph_baked_only = (request = 10)
		return 0
	}
	ph_baked_only = false
	if (request = 9)
		return 0
	if (request = 7)
	{
		tl_keyframes_deselect_all()
		with (obj_keyframe)
			if (ph_baked)
				tl_keyframe_select(id)
		app_update_tl_edit()
		return 0
	}
	physics_bake(request)
}

// Build snapshots before inserting any keys. Never feed the new frames back
// into the same simulation, and never displace an occupied manual frame.
function physics_bake(request)
{
	var batch = history_set(action_ph_keys);
	batch.ph_records = []
	batch.ph_removal = true
	var startframe = ph_first;
	var endframe = max(ph_first, ph_last);
	if (request = 6)
	{
		startframe = (timeline_region_start != null ? timeline_region_start : 0)
		endframe = (timeline_region_end != null ? timeline_region_end : timeline_length)
	}
	var counttargets = 0;
	with (obj_timeline)
	{
		ph_samples = []
		ph_target = (request = 2 || request = 6 || selected)
		if (request = 4 && type != e_tl_type.MODEL_PART)
			ph_target = false
		if (request != 3 && (!ph_mode || !value_type[e_value_type.TRANSFORM]))
			ph_target = false
		if (ph_target)
		{
			counttargets++
			physics_clear_keys(batch)
		}
	}
	if (request != 3 && counttargets > 0)
	{
		batch.ph_removal = false
		var destframe = timeline_marker;
		ph_replay = true
		ph_running = true
		ph_baking = true
		for (var tick = startframe; tick <= endframe; tick++)
		{
			physics_unpose()
			timeline_marker = tick
			timeline_marker_previous = tick - 1
			app_update_animate(true)
			if ((tick - startframe) mod ph_stride = 0 || tick = endframe)
				with (obj_timeline)
					if (ph_target && ph_apply)
						physics_sample(tick)
		}
		ph_replay = false
		ph_baking = false
		physics_release()
		timeline_marker = destframe
		with (obj_timeline)
			if (ph_target)
			{
				ph_signature = physics_source()
				physics_write_keys(batch)
			}
	}
	physics_refresh_keys()
	physics_validate()
}

function physics_sample(tick)
{
	var samplevalues = array_copy_1d(value);
	for (var axis = 0; axis < 3; axis++)
	{
		samplevalues[e_value.ROT_X + axis] += ph_offset[axis]
		samplevalues[e_value.BEND_ANGLE_X + axis] += ph_offset[axis + 3]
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
	ph_stale = false
}

function physics_record(batch, entry)
{
	var snapshot = [];
	for (var v = 0; v < e_value.amount; v++)
		snapshot[v] = tl_value_get_save_id(v, entry.value[v])
	with (batch)
		array_push(ph_records, [other.save_id, entry.position, snapshot, other.animated, ph_removal, other.ph_signature])
}

function action_ph_keys()
{
	var records = history_data.ph_records;
	
	for (var j = array_length(records) - 1; j >= 0; j--)
	{
		var rec = records[history_undo ? j : array_length(records) - 1 - j];
		var removing = (rec[4] != history_undo);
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
				ph_signature = rec[5]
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
	ph_check = true
	ph_dirty = true
	timeline_marker_previous = -1
	tl_update_length()
	if (setting_timeline_hide_nonanimated)
		tl_update_list()
	app_update_tl_edit()
	project_update_counts()
}

function physics_before_export()
{
	action_tl_play_break()
	ph_request = 0
	physics_release()
	physics_validate()
	var missing = false, outdated = false;
	with (obj_timeline)
	{
		if (ph_stale)
			outdated = true
		if (ph_mode != 0 && !ph_has_bake)
			missing = true
	}
	// Re-evaluate the clean frame even for still image export.
	app_update_animate()
	if (missing || outdated)
	{
		var message = (outdated ? text_get("physics/warning") + " " : "") + text_get("physics/unbaked");
		return show_message_ext("Mine-imator", message, text_get("physics/proceed"), text_get("physics/back"), text_get("physics/cancel")) = 0
	}
	return true
}
