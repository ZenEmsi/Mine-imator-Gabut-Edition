// A fixed timeline tick reads the clean pose of every target before any offset
// is applied. Fractional previews predict from the last committed tick.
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
	var contacts = false;
	var advance = (floor(timeline_marker) > ph_frame);
	var portion = (advance ? 1 : clamp(timeline_marker - ph_frame, 0, 1));
	with (obj_timeline)
	{
		if ((app.ph_baking && !ph_target && !ph_peer) || ph_mode = 0 || ph_has_bake || type = e_tl_type.MODIFIER || !value_type[e_value_type.TRANSFORM])
			continue
		if (portion > 0)
			physics_integrate(portion)
		if (portion > 0 && type = e_tl_type.MODEL_PART && (ph_params[21] || ph_params[22]))
			contacts = true
		ph_apply = true
		update_matrix = true
	}
	ph_frame = floor(timeline_marker)
	tl_update_matrix(false, false)
	if (array_length(project_use_path_tl_array) > 0)
		tl_update_matrix(true, false)
	if (contacts)
		physics_contacts(advance)
}

function physics_bound(channel, positive)
{
	if (ph_params[23])
		return abs(ph_params[24 + channel * 2 + (positive ? 1 : 0)])
	return ph_params[channel < 3 ? 9 : 10]
}

function physics_limit(channel, amount)
{
	return clamp(amount, -physics_bound(channel, false), physics_bound(channel, true))
}

function physics_integrate(portion)
{
	var bendinput = vec3(value[e_value.BEND_ANGLE_X], value[e_value.BEND_ANGLE_Y], value[e_value.BEND_ANGLE_Z]);
	if (!ph_seed)
	{
		ph_position = array_create(6, 0)
		ph_velocity = array_create(6, 0)
		ph_offset = array_create(6, 0)
		ph_filter = array_create(6, 0)
		ph_contact = array_create(6, 0)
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
		// A local -Z tip moves toward +X for positive roll and -Y for
		// positive pitch. The spring subtracts its input from the pose.
		delta[X] += radtodeg(arctan2(travel[Z], 20))
		delta[X] -= radtodeg(arctan2(travel[Y], 8))
		delta[Y] += radtodeg(arctan2(travel[X], 8))
		var pendulum = ph_params[19];
		var nextslot = (ph_cursor + 1) mod 10;
		var motionfps = max(1, app.project_tempo) / max(portion, 0.00001);
		var pull = point3D_copy(ph_pull);
		var smoothalpha = (ph_params[37] > 0 ? 1 - power(0.36787944117, 1000 / (motionfps * ph_params[37])) : 1);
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
			// At 100% the rest direction is world down. Extra gravity speeds
			// recovery without pushing past vertical. Return to zero after a full turn.
			var gravity = ph_params[20] * 0.01;
			var blendpull = 1 - power(0.36787944117, (14 + 12 * gravity) / motionfps);
			pull[X] = lerp(ph_pull[X], pullx, blendpull)
			pull[Y] = lerp(ph_pull[Y], pully, blendpull)
			if (portion >= 1)
				ph_pull = point3D_copy(pull)
			pull = point3D_mul(pull, min(1, gravity))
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
			var cap = max(physics_bound(channel, false), physics_bound(channel, true));
			var weight = ph_params[8] * 0.01;
			if (bending)
			{
				// Invert parent motion only. Authored Bend is already in joint coordinates.
				if (model_part.bend_invert[axis])
					drive = -drive
				drive += angle_difference_fix(bendinput[axis], ph_lastbend[axis])
				var delayed = motion_axis(2, ph_delay[axis], 0, drive / portion, motionfps, 0, 0, 0, ph_params[6] * 0.01, 0, ph_params[11] * 0.001);
				if (portion >= 1)
					ph_delay[axis] = delayed
				drive = delayed * portion
				weight *= ph_params[12] * 0.01
			}
			// Delay the input, not the pose. The pendulum keeps its momentum
			// even after the parent stops. Ten slots cover 8 ticks + interpolation.
			if (pendulum)
			{
				var slot = channel * 10;
				ph_drive_history[slot + nextslot] = drive / portion
				var recent = (nextslot + 10 - ph_lag) mod 10;
				var older = (recent + 9) mod 10;
				drive = lerp(ph_drive_history[slot + recent], ph_drive_history[slot + older], ph_phase) * portion
			}
			var prevpos = ph_position[channel];
			var prevvel = ph_velocity[channel];
			var inertia = ph_params[2] * ph_params[5] * 0.0001;
			var nextpos = motion_axis(pendulum ? 3 : 0, prevpos, prevvel, drive, motionfps, ph_params[3], ph_params[4], inertia, ph_params[6] * 0.01, ph_params[7] * 0.01, cap)
			var nextvel = motion_axis(pendulum ? 4 : 1, prevpos, prevvel, drive, motionfps, ph_params[3], ph_params[4], inertia, ph_params[6] * 0.01, ph_params[7] * 0.01, cap)
			var vid = (bending ? e_value.BEND_ANGLE_X : e_value.ROT_X) + axis;
			var sag = 0;
			if (ph_params[20] > 0 && axis != Z)
			{
				// Share one angular budget between rotation and bend. Assign
				// any remaining travel to the other joint if one hits its stop.
				var rcap = (ph_mode != 2 && ph_params[13 + axis] ? physics_bound(axis, pull[axis] >= 0) : 0);
				var bcap = 0;
				var bsign = 1;
				if (ph_mode != 1 && ph_params[16 + axis] && type = e_tl_type.MODEL_PART && model_part != null && model_part.bend_part != null && model_part.bend_axis[axis])
				{
					bsign = (model_part.bend_invert[axis] ? -1 : 1)
					var currentbend = value[e_value.BEND_ANGLE_X + axis];
					var room = (pull[axis] * bsign >= 0 ? model_part.bend_direction_max[axis] - currentbend : currentbend - model_part.bend_direction_min[axis]);
					bcap = clamp(room, 0, physics_bound(3 + axis, pull[axis] * bsign >= 0)) * clamp(ph_params[12] * 0.01, 0, 1)
				}
				var amount = min(abs(pull[axis]), rcap + bcap);
				var rpart = clamp(amount * 0.65, max(0, amount - bcap), min(amount, rcap));
				sag = sign(pull[axis]) * (bending ? (amount - rpart) * bsign : rpart)
			}
			// Avoid doubling the inertial kick when Rotation and Bend share an axis.
			if (ph_mode = 3 && type = e_tl_type.MODEL_PART && model_part != null && model_part.bend_part != null && model_part.bend_axis[axis] && ph_params[13 + axis] && ph_params[16 + axis])
				weight *= (bending ? 0.55 : 0.75)
			var filtered = lerp(ph_filter[channel], nextpos * weight + sag, smoothalpha);
			var carry = ph_contact[channel] * power(0.36787944117, 14 / motionfps);
			if (portion >= 1)
			{
				ph_position[channel] = nextpos
				ph_velocity[channel] = nextvel
				ph_filter[channel] = physics_limit(channel, filtered)
				ph_contact[channel] = carry
			}
			var goal = tl_value_clamp_constraint(vid, value[vid] + filtered + carry);
			if (bending)
				goal = clamp(goal, model_part.bend_direction_min[axis], model_part.bend_direction_max[axis])
			ph_offset[channel] = physics_limit(channel, goal - value[vid])
		}
		if (portion < 1)
			return 0
		if (pendulum)
			ph_cursor = nextslot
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
	var source = "spring3:" + string(app.project_tempo) + ":" + string(app.ph_first) + ":" + string(app.ph_last) + ":" + string(app.ph_stride);
	var node = id;
	var depth = 0;
	while (node != app && node != null && instance_exists(node) && depth < 256)
	{
		source += "|" + string(node.save_id)
		for (var j = 0; j < array_length(node.ph_params); j++)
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
	// A collision bake also depends on authored motion outside the parent chain.
	if (ph_params[21] || ph_params[22])
	{
		var ownerid = physics_hit_root();
		var targetid = id;
		with (obj_timeline)
			if (id != targetid && type = e_tl_type.MODEL_PART && physics_hit_root() = ownerid)
			{
				source += "|" + string(save_id) + "," + string(hide)
				for (var p = 0; p < array_length(ph_params); p++)
					source += "," + string(ph_params[p])
				for (var f = -1; f < ds_list_size(keyframe_list); f++)
				{
					var vals = value_default;
					if (f >= 0)
					{
						var keyobj = keyframe_list[|f];
						if (keyobj.ph_baked)
							continue
						source += ";" + string(keyobj.position) + ":" + string(keyobj.value[e_value.TRANSITION])
						vals = keyobj.value
					}
					for (var u = e_value.POS_X; u <= e_value.BEND_ANGLE_Z; u++)
						source += "," + string(vals[u])
				}
			}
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
	var contactrigs = [];
	with (obj_timeline)
	{
		ph_samples = []
		ph_peer = false
		ph_target = (request = 2 || request = 6 || selected)
		if (request = 4 && type != e_tl_type.MODEL_PART)
			ph_target = false
		if (request != 3 && (!ph_mode || !value_type[e_value_type.TRANSFORM]))
			ph_target = false
		if (ph_target)
		{
			counttargets++
			if (request != 3 && (ph_params[21] || ph_params[22]))
				array_push(contactrigs, physics_hit_root())
			physics_clear_keys(batch)
		}
	}
	if (request != 3 && counttargets > 0)
	{
		// Evaluate other springs on this rig, but sample only the requested targets.
		if (array_length(contactrigs) > 0)
			with (obj_timeline)
				if (ph_mode > 0 && !ph_target)
				{
					var ownerid = physics_hit_root();
					for (var r = 0; r < array_length(contactrigs); r++)
						if (contactrigs[r] = ownerid)
							ph_peer = true
				}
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

// Rotation-only frame: bounds are in world units, even for scaled rigs.
// The transform passed to tl_get_bounds includes no translation.
function physics_hit_shape()
{
	ph_basis_hit = matrix_copy(matrix_rotation)
	ph_basis_hit[MAT_X] = 0
	ph_basis_hit[MAT_Y] = 0
	ph_basis_hit[MAT_Z] = 0
	ph_inverse_hit = matrix_inverse_ext(ph_basis_hit)
	ph_box = tl_get_bounds(true, ph_inverse_hit)
	if (ph_box = null)
		return false
	var lo = ph_box[0];
	var hi = ph_box[1];
	var span = point3D_sub(hi, lo);
	var major = Z;
	if (span[X] > span[major])
		major = X
	if (span[Y] > span[major])
		major = Y
	if (span[major] < 0.0001)
		return false
	var thickness = min(span[(major + 1) mod 3], span[(major + 2) mod 3]);
	ph_center = point3D_mul_matrix(point3D_mul(point3D_add(lo, hi), 0.5), ph_basis_hit)
	ph_extent = vec3_length(span) * 0.5
	ph_radius = max(span[major] * 0.035, thickness * 0.48) * ph_params[36] * 0.01
	var p0 = point3D_mul(point3D_add(lo, hi), 0.5);
	var p1 = point3D_copy(p0);
	var inset = min(ph_radius, span[major] * 0.49);
	p0[major] = lo[major] + inset
	p1[major] = hi[major] - inset
	ph_start = point3D_mul_matrix(p0, ph_basis_hit)
	ph_end = point3D_mul_matrix(p1, ph_basis_hit)
	return true
}

function physics_hit_box(probe, rad, lo, hi, pivot)
{
	var closest = vec3(0);
	for (var k = 0; k < 3; k++)
		closest[k] = clamp(probe[k], lo[k], hi[k])
	var sep = point3D_sub(probe, closest);
	var dist = vec3_length(sep);
	if (dist >= rad)
		return vec3(0)
	if (dist > 0.000001)
		return point3D_mul(sep, (rad - dist) / dist)
	// Inside a solid favour the side we entered from. Selecting the
	// nearest face alone can eject a strand through the opposite cheek.
	var entry = 0;
	var entryaxis = -1;
	for (var dim = 0; dim < 3; dim++)
	{
		var edge = clamp(pivot[dim], lo[dim], hi[dim]);
		var distancein = abs(edge - pivot[dim]);
		if (distancein > 0.0001)
		{
			var fractionin = distancein / max(0.000001, abs(probe[dim] - pivot[dim]));
			if (fractionin > entry)
			{
				entryaxis = dim
				entry = fractionin
			}
		}
	}
	if (entryaxis >= 0)
	{
		var outward = vec3(0);
		outward[entryaxis] = (pivot[entryaxis] < lo[entryaxis] ? lo[entryaxis] - rad : hi[entryaxis] + rad) - probe[entryaxis]
		return outward
	}
	var best = 1000000000;
	var pushout = vec3(0);
	for (var k = 0; k < 3; k++)
	{
		var lower = probe[k] - lo[k];
		var upper = hi[k] - probe[k];
		if (min(lower, upper) < best)
		{
			best = min(lower, upper)
			pushout = vec3(0)
			pushout[k] = (lower < upper ? -1 : 1) * (best + rad)
		}
	}
	return pushout
}

function physics_hit_capsule(probe, rad, p0, p1, fallback)
{
	var linevec = point3D_sub(p1, p0);
	var rel = point3D_sub(probe, p0);
	var along = clamp(vec3_dot(rel, linevec) / max(0.00000001, vec3_dot(linevec, linevec)), 0, 1);
	var sep = point3D_sub(rel, point3D_mul(linevec, along));
	var dist = vec3_length(sep);
	if (dist >= rad)
		return vec3(0)
	if (dist < 0.000001)
		return point3D_mul(fallback, rad / max(0.000001, vec3_length(fallback)))
	return point3D_mul(sep, (rad - dist) / dist)
}

// Closest point on the first finite segment to the second. Include
// endpoints and the parallel and zero-length cases.
function physics_pair_fraction(a0, a1, b0, b1)
{
	var u = point3D_sub(a1, a0);
	var v = point3D_sub(b1, b0);
	var w = point3D_sub(a0, b0);
	var uu = max(0.00000001, vec3_dot(u, u));
	var vv = max(0.00000001, vec3_dot(v, v));
	var uv = vec3_dot(u, v);
	var uw = vec3_dot(u, w);
	var vw = vec3_dot(v, w);
	var den = uu * vv - uv * uv;
	var first = (den > 0.00000001 ? clamp((uv * vw - vv * uw) / den, 0, 1) : 0);
	var second = clamp((uv * first + vw) / vv, 0, 1);
	return clamp((uv * second - uw) / uu, 0, 1)
}

// Collect every correction from the same posed snapshot before changing it.
function physics_hit_solve(parts, idx)
{
	var totalpush = vec3(0);
	var segment = point3D_sub(ph_end, ph_start);
	for (var j = 0; j < array_length(parts); j++)
	{
		var obstacle = parts[j];
		if (idx = j || obstacle.ph_rig != ph_rig || obstacle.ph_box = null)
			continue
		var spring = (obstacle.ph_mode > 0);
		if (spring ? !ph_params[22] : !ph_params[21])
			continue
		if (spring && (parent = obstacle || obstacle.parent = id))
			continue
		if (point3D_distance(ph_center, obstacle.ph_center) > ph_extent + obstacle.ph_extent + ph_radius + obstacle.ph_radius)
			continue
		var fallback = point3D_sub(world_pos, obstacle.world_pos);
		if (vec3_length(fallback) < 0.000001)
			fallback = vec3((idx < j ? -1 : 1), 0, 0)
		var separation = vec3(0);
		var strongest = 0;
		var samples = (spring ? 3 : clamp(ceil(vec3_length(segment) / max(ph_radius, 0.001)), 4, 12));
		var pairpos = (spring ? physics_pair_fraction(ph_start, ph_end, obstacle.ph_start, obstacle.ph_end) : 0);
		var pivotlocal = point3D_mul_matrix(world_pos, obstacle.ph_inverse_hit);
		for (var sampleid = (spring ? -1 : 0); sampleid <= samples; sampleid++)
		{
			var probe = point3D_add(ph_start, point3D_mul(segment, (sampleid < 0 ? pairpos : sampleid / samples)));
			var arm = point3D_sub(probe, world_pos);
			var lever = vec3_length(arm);
			if (lever < ph_radius * 1.1)
				continue
			var correction = vec3(0);
			if (spring)
			{
				correction = physics_hit_capsule(probe, ph_radius + obstacle.ph_radius, obstacle.ph_start, obstacle.ph_end, fallback)
				if (obstacle.ph_apply && obstacle.ph_params[22])
					correction = point3D_mul(correction, 0.5)
			}
			else
			{
				var localprobe = point3D_mul_matrix(probe, obstacle.ph_inverse_hit);
				correction = point3D_mul_matrix(physics_hit_box(localprobe, ph_radius, obstacle.ph_box[0], obstacle.ph_box[1], pivotlocal), obstacle.ph_basis_hit)
			}
			// Mine-imator uses negative right-handed Euler angles.
			var torque = vec3_cross(correction, arm);
			var magnitude = vec3_length(torque);
			var turn = radtodeg(arctan2(magnitude, lever * lever));
			if (turn > strongest && magnitude > 0.000001)
			{
				strongest = turn
				separation = point3D_mul(torque, turn / magnitude)
			}
		}
		// Project only the unresolved component of each contact normal.
		if (strongest > 0.001)
		{
			var covered = clamp(vec3_dot(totalpush, separation) / sqr(strongest), 0, 1);
			totalpush = point3D_add(totalpush, point3D_mul(separation, 1 - covered))
		}
	}
	ph_resolve = point3D_mul_matrix(totalpush, ph_inverse_hit)
}

function physics_hit_apply(commitstep)
{
	var changed = false;
	for (var axis = 0; axis < 3; axis++)
	{
		var remaining = clamp(ph_resolve[axis] * 0.78, -10, 10);
		for (var channel = axis; channel < 6; channel += 3)
		{
			var bending = (channel >= 3);
			if (abs(remaining) < 0.01 || !ph_params[13 + channel] || (bending ? ph_mode = 1 : ph_mode = 2))
				continue
			if (bending && (model_part.bend_part = null || !model_part.bend_axis[axis]))
				continue
			var polarity = (bending && model_part.bend_invert[axis] ? -1 : 1);
			var vid = (bending ? e_value.BEND_ANGLE_X : e_value.ROT_X) + axis;
			
			var before = ph_offset[channel];
			var goal = tl_value_clamp_constraint(vid, value[vid] + before + remaining * polarity);
			if (bending)
				goal = clamp(goal, model_part.bend_direction_min[axis], model_part.bend_direction_max[axis])
			ph_offset[channel] = physics_limit(channel, goal - value[vid])
			var applied = ph_offset[channel] - before;
			if (abs(applied) > 0.0001)
			{
				changed = true
				remaining -= applied * polarity
				if (commitstep)
				{
					ph_contact[channel] = clamp(ph_contact[channel] + applied, -90, 90)
					if (ph_velocity[channel] * applied < 0)
						ph_velocity[channel] *= 0.15
				}
			}
		}
	}
	if (changed)
		update_matrix = true
	return changed
}

function physics_hit_root()
{
	var node = id;
	var hops = 0;
	while (node.parent != null && node.parent != app && instance_exists(node.parent) && hops < 256)
	{
		node = node.parent
		hops++
	}
	return node
}

function physics_contacts(commitstep)
{
	var rigs = [];
	with (obj_timeline)
		if (ph_apply && type = e_tl_type.MODEL_PART && (ph_params[21] || ph_params[22]))
		{
			ph_rig = physics_hit_root()
			array_push(rigs, ph_rig)
		}
	var parts = [];
	with (obj_timeline)
	{
		if (type != e_tl_type.MODEL_PART || model_part = null || model_part.shape_list = null)
			continue
		ph_rig = physics_hit_root()
		for (var r = 0; r < array_length(rigs); r++)
			if (rigs[r] = ph_rig)
			{
				if (physics_hit_shape())
					array_push(parts, id)
				break
			}
	}
	for (var passid = 0; passid < 4; passid++)
	{
		var dirty = false;
		for (var i = 0; i < array_length(parts); i++)
			with (parts[i])
				if (ph_box != null && ph_apply && (ph_params[21] || ph_params[22]))
					physics_hit_solve(parts, i)
		for (var i = 0; i < array_length(parts); i++)
			with (parts[i])
				if (ph_box != null && ph_apply && (ph_params[21] || ph_params[22]) && physics_hit_apply(commitstep))
					dirty = true
		if (!dirty)
			break
		tl_update_matrix(false, false)
		if (array_length(project_use_path_tl_array) > 0)
			tl_update_matrix(true, false)
		if (passid < 3)
			for (var i = 0; i < array_length(parts); i++)
				with (parts[i])
					if (ph_apply)
						physics_hit_shape()
	}
}
