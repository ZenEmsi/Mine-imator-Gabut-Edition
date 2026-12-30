function physics_controls() {}

function action_ph_live(nval)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_live, ph_live, nval, false)
	ph_live = nval
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_gravity(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_gravity, ph_gravity, clamp(ph_gravity * add + nval, -100, 100), true)
	ph_gravity = clamp(ph_gravity * add + nval, -100, 100)
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_steps(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_steps, ph_steps, round(clamp(ph_steps * add + nval, 1, 16)), true)
	ph_steps = round(clamp(ph_steps * add + nval, 1, 16))
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_floor_on(nval)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_floor_on, ph_floor_on, nval, false)
	ph_floor_on = nval
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_ground(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_ground, ph_ground, clamp(ph_ground * add + nval, -100000, 100000), true)
	ph_ground = clamp(ph_ground * add + nval, -100000, 100000)
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_wind(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_wind, ph_wind, clamp(ph_wind * add + nval, 0, 100), true)
	ph_wind = clamp(ph_wind * add + nval, 0, 100)
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_heading(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_heading, ph_heading, round(clamp(ph_heading * add + nval, -360, 360)), true)
	ph_heading = round(clamp(ph_heading * add + nval, -360, 360))
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_gust(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_gust, ph_gust, clamp(ph_gust * add + nval, 0, 1), true)
	ph_gust = clamp(ph_gust * add + nval, 0, 1)
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_particles(nval)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_particles, ph_particles, nval, false)
	ph_particles = nval
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_first(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_first, ph_first, round(clamp(ph_first * add + nval, 0, 99999)), true)
	ph_first = round(clamp(ph_first * add + nval, 0, 99999))
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_last(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_last, ph_last, round(clamp(ph_last * add + nval, 0, 99999)), true)
	ph_last = round(clamp(ph_last * add + nval, 0, 99999))
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_stride(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_stride, ph_stride, round(clamp(ph_stride * add + nval, 1, 60)), true)
	ph_stride = round(clamp(ph_stride * add + nval, 1, 60))
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_mode(nval)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_mode = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_mode, false);
		with (obj_timeline)
			if (selected)
			{
				var changeval = nval;
				with (hobj)
					history_save_var(other.id, other.ph_mode, changeval)
				ph_mode = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_motion(nval)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_motion = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_motion, false);
		with (obj_timeline)
			if (selected)
			{
				var changeval = nval;
				with (hobj)
					history_save_var(other.id, other.ph_motion, changeval)
				ph_motion = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_shape(nval)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_shape = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_shape, false);
		with (obj_timeline)
			if (selected)
			{
				var changeval = nval;
				with (hobj)
					history_save_var(other.id, other.ph_shape, changeval)
				ph_shape = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_sx(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_sx = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_sx, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_sx * add + nval, 0.1, 1024);
				with (hobj)
					history_save_var(other.id, other.ph_sx, changeval)
				ph_sx = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_sy(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_sy = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_sy, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_sy * add + nval, 0.1, 1024);
				with (hobj)
					history_save_var(other.id, other.ph_sy, changeval)
				ph_sy = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_sz(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_sz = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_sz, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_sz * add + nval, 0.1, 1024);
				with (hobj)
					history_save_var(other.id, other.ph_sz, changeval)
				ph_sz = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_mass(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_mass = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_mass, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_mass * add + nval, 0.01, 10000);
				with (hobj)
					history_save_var(other.id, other.ph_mass, changeval)
				ph_mass = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_friction(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_friction = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_friction, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_friction * add + nval, 0, 1);
				with (hobj)
					history_save_var(other.id, other.ph_friction, changeval)
				ph_friction = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_bounce(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_bounce = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_bounce, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_bounce * add + nval, 0, 1);
				with (hobj)
					history_save_var(other.id, other.ph_bounce, changeval)
				ph_bounce = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_damping(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_damping = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_damping, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_damping * add + nval, 0, 1);
				with (hobj)
					history_save_var(other.id, other.ph_damping, changeval)
				ph_damping = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_spring(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_spring = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_spring, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = round(clamp(ph_spring * add + nval, 1, 600));
				with (hobj)
					history_save_var(other.id, other.ph_spring, changeval)
				ph_spring = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_drag(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_drag = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_drag, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_drag * add + nval, 0, 40);
				with (hobj)
					history_save_var(other.id, other.ph_drag, changeval)
				ph_drag = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_both(nval)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_both = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_both, false);
		with (obj_timeline)
			if (selected)
			{
				var changeval = nval;
				with (hobj)
					history_save_var(other.id, other.ph_both, changeval)
				ph_both = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_corners(nval)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_corners = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_corners, false);
		with (obj_timeline)
			if (selected)
			{
				var changeval = nval;
				with (hobj)
					history_save_var(other.id, other.ph_corners, changeval)
				ph_corners = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_grid(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_grid = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_grid, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = round(clamp(ph_grid * add + nval, 2, 16));
				with (hobj)
					history_save_var(other.id, other.ph_grid, changeval)
				ph_grid = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}

function action_ph_bend_mix(nval, add)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
					ph_bend_mix = (history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
	}
	else
	{
		var hobj = history_save_var_start(action_ph_bend_mix, true);
		with (obj_timeline)
			if (selected)
			{
				var changeval = clamp(ph_bend_mix * add + nval, 0, 100);
				with (hobj)
					history_save_var(other.id, other.ph_bend_mix, changeval)
				ph_bend_mix = changeval
			}
	}
	ph_dirty = true
	timeline_marker_previous = -1
}
