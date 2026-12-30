function render_fx_vertex_snap(prevsurf)
{
	var snap_amount = render_camera_effects[e_value.CAM_FX_VERTEX_SNAP_AMOUNT];
	if (snap_amount <= 1)
		return prevsurf

	var snap_width = max(1, floor(render_width / snap_amount));
	var snap_height = max(1, floor(render_height / snap_amount));
	var temp_surf = surface_create(snap_width, snap_height);
	if (!surface_exists(temp_surf))
		return prevsurf

	var resultsurf = render_high_get_apply_surface();
	var filter_prev = gpu_get_tex_filter();
	surface_set_target(temp_surf)
	{
		draw_clear_alpha(c_black, 0)
		gpu_set_tex_filter(false)
		draw_surface_ext(prevsurf, 0, 0, snap_width / render_width, snap_height / render_height, 0, c_white, 1)
	}
	surface_reset_target()

	surface_set_target(resultsurf)
	{
		draw_clear_alpha(c_black, 0)
		gpu_set_tex_filter(false)
		draw_surface_ext(temp_surf, 0, 0, render_width / snap_width, render_height / snap_height, 0, c_white, 1)
	}
	surface_reset_target()
	surface_free(temp_surf)
	gpu_set_tex_filter(filter_prev)
	return resultsurf
}
