function render_fx_heat_distortion(prevsurf)
{
	var resultsurf = render_high_get_apply_surface();
	gpu_set_texfilter(true)
	surface_set_target(resultsurf)
	{
		draw_clear_alpha(c_black, 0)
		with (shader_map[?shader_high_heat_distortion])
		{
			shader_use()
			render_set_uniform(e_uniform.TIME, (app.timeline_marker / 10) * render_camera_effects[e_value.CAM_FX_HEAT_DISTORTION_SPEED])
			render_set_uniform(e_uniform.STRENGTH, render_camera_effects[e_value.CAM_FX_HEAT_DISTORTION_STRENGTH] / 100)
			render_set_uniform(e_uniform.SIZE, render_camera_effects[e_value.CAM_FX_HEAT_DISTORTION_SCALE])
			render_set_uniform_vec2(e_uniform.SCREEN_SIZE, render_width, render_height)
		}
		draw_surface_exists(prevsurf, 0, 0)
		with (shader_map[?shader_high_heat_distortion])
			shader_clear()
	}
	surface_reset_target()
	gpu_set_texfilter(false)
	return resultsurf
}
