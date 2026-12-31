function physics_controls() {}

function physics_parameters(index, nval, add, callback)
{
	if (history_undo || history_redo)
	{
		with (history_data)
			for (var t = 0; t < save_var_amount; t++)
				with (save_id_find(save_var_save_id[t]))
				{
					ph_params = array_copy_1d(history_undo ? other.save_var_old_value[t] : other.save_var_new_value[t])
					ph_mode = ph_params[0]
				}
	}
	else
	{
		var presets = [[65, 42, 12, 75, 85, 10, 75, 18, 25, 100, 70],
			[100, 100, 10, 90, 120, 65, 85, 35, 40, 70, 80],
			[110, 145, 8, 90, 115, 110, 85, 40, 45, 55, 75],
			[85, 55, 18, 140, 65, 15, 90, 30, 35, 150, 75],
			[100, 68, 10, 80, 100, 35, 85, 35, 50, 120, 95],
			[55, 260, 30, 55, 140, 5, 80, 12, 15, 20, 50],
			[100, 90, 12, 80, 100, 25, 75, 25, 30, 65, 70]];
		var hobj = history_save_var_start(callback, (index >= 2 && index <= 12) || index = 20 || index >= 24);
		with (obj_timeline)
			if (selected && type != e_tl_type.MODIFIER && value_type[e_value_type.TRANSFORM])
			{
				var params = array_copy_1d(ph_params);
				params[index] = round(params[index] * add + nval)
				if (index = 1 && nval < 7)
				{
					for (var j = 2; j <= 12; j++)
						params[j] = presets[nval][j - 2]
				}
				else if (index >= 2 && index < 19)
					params[1] = 7
				with (hobj)
					history_save_var(other.id, other.ph_params, params)
				ph_params = params
				ph_mode = params[0]
			}
	}
	ph_dirty = true
	ph_check = true
	timeline_marker_previous = -1
}

function action_ph_mode(nval)
{
	physics_parameters(0, nval, 0, action_ph_mode)
}

function action_ph_preset(nval)
{
	physics_parameters(1, nval, 0, action_ph_preset)
}

function action_ph_strength(nval, add)
{
	physics_parameters(2, nval, add, action_ph_strength)
}

function action_ph_stiff(nval, add)
{
	physics_parameters(3, nval, add, action_ph_stiff)
}

function action_ph_damp(nval, add)
{
	physics_parameters(4, nval, add, action_ph_damp)
}

function action_ph_inertia(nval, add)
{
	physics_parameters(5, nval, add, action_ph_inertia)
}

function action_ph_speed(nval, add)
{
	physics_parameters(6, nval, add, action_ph_speed)
}

function action_ph_over(nval, add)
{
	physics_parameters(7, nval, add, action_ph_over)
}

function action_ph_influence(nval, add)
{
	physics_parameters(8, nval, add, action_ph_influence)
}

function action_ph_rotmax(nval, add)
{
	physics_parameters(9, nval, add, action_ph_rotmax)
}

function action_ph_bendmax(nval, add)
{
	physics_parameters(10, nval, add, action_ph_bendmax)
}

function action_ph_delay(nval, add)
{
	physics_parameters(11, nval, add, action_ph_delay)
}

function action_ph_bendweight(nval, add)
{
	physics_parameters(12, nval, add, action_ph_bendweight)
}

function action_ph_rx(nval)
{
	physics_parameters(13, nval, 0, action_ph_rx)
}

function action_ph_ry(nval)
{
	physics_parameters(14, nval, 0, action_ph_ry)
}

function action_ph_rz(nval)
{
	physics_parameters(15, nval, 0, action_ph_rz)
}

function action_ph_bx(nval)
{
	physics_parameters(16, nval, 0, action_ph_bx)
}

function action_ph_by(nval)
{
	physics_parameters(17, nval, 0, action_ph_by)
}

function action_ph_bz(nval)
{
	physics_parameters(18, nval, 0, action_ph_bz)
}

function action_ph_pendulum(nval)
{
	physics_parameters(19, nval, 0, action_ph_pendulum)
}

function action_ph_gravity(nval, add)
{
	physics_parameters(20, nval, add, action_ph_gravity)
}

function action_ph_body(nval)
{
	physics_parameters(21, nval, 0, action_ph_body)
}

function action_ph_springs(nval)
{
	physics_parameters(22, nval, 0, action_ph_springs)
}

function action_ph_first(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_first, ph_first, round(clamp(ph_first * add + nval, 0, 99999)), true)
	ph_first = round(clamp(ph_first * add + nval, 0, 99999))
	ph_dirty = true
	ph_check = true
	timeline_marker_previous = -1
}

function action_ph_last(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_last, ph_last, round(clamp(ph_last * add + nval, 0, 99999)), true)
	ph_last = round(clamp(ph_last * add + nval, 0, 99999))
	ph_dirty = true
	ph_check = true
	timeline_marker_previous = -1
}

function action_ph_stride(nval, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_ph_stride, ph_stride, round(clamp(ph_stride * add + nval, 1, 60)), true)
	ph_stride = round(clamp(ph_stride * add + nval, 1, 60))
	ph_dirty = true
	ph_check = true
	timeline_marker_previous = -1
}


function action_ph_axislimits(nval)
{
	physics_parameters(23, nval, 0, action_ph_axislimits)
}

function action_ph_rxmin(nval, add)
{
	physics_parameters(24, nval, add, action_ph_rxmin)
}

function action_ph_rxmax(nval, add)
{
	physics_parameters(25, nval, add, action_ph_rxmax)
}

function action_ph_rymin(nval, add)
{
	physics_parameters(26, nval, add, action_ph_rymin)
}

function action_ph_rymax(nval, add)
{
	physics_parameters(27, nval, add, action_ph_rymax)
}

function action_ph_rzmin(nval, add)
{
	physics_parameters(28, nval, add, action_ph_rzmin)
}

function action_ph_rzmax(nval, add)
{
	physics_parameters(29, nval, add, action_ph_rzmax)
}

function action_ph_bxmin(nval, add)
{
	physics_parameters(30, nval, add, action_ph_bxmin)
}

function action_ph_bxmax(nval, add)
{
	physics_parameters(31, nval, add, action_ph_bxmax)
}

function action_ph_bymin(nval, add)
{
	physics_parameters(32, nval, add, action_ph_bymin)
}

function action_ph_bymax(nval, add)
{
	physics_parameters(33, nval, add, action_ph_bymax)
}

function action_ph_bzmin(nval, add)
{
	physics_parameters(34, nval, add, action_ph_bzmin)
}

function action_ph_bzmax(nval, add)
{
	physics_parameters(35, nval, add, action_ph_bzmax)
}

function action_ph_radius(nval, add)
{
	physics_parameters(36, nval, add, action_ph_radius)
}

function action_ph_smooth(nval, add)
{
	physics_parameters(37, nval, add, action_ph_smooth)
}
