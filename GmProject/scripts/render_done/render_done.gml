function render_done()
{
	// Bilinear upscale makes the deliberately low-resolution interaction preview
	// soft while preserving the normal viewport dimensions.
	if (render_interaction_preview && surface_exists(render_target))
	{
		var previewindex = (render_target = render_surface[3] ? 4 : 3);
		var preview = surface_require(render_surface[previewindex], render_output_width, render_output_height, false, surface_rgba8unorm);
		var previousfilter = gpu_get_tex_filter();
		gpu_set_tex_filter(true)
		surface_set_target(preview)
		{
			draw_clear_alpha(c_black, 0)
			draw_surface_ext(render_target, 0, 0, render_output_width / render_width, render_output_height / render_height, 0, c_white, 1)
		}
		surface_reset_target()
		gpu_set_tex_filter(previousfilter)
		render_surface[previewindex] = preview
		render_target = preview
	}

	// Resolve BLUDS supersampling to the requested output size with a box filter.
	if (render_ave_scale > 1 && surface_exists(render_target))
	{
		var downsampleindex = (render_target = render_surface[3] ? 4 : 3);
		var downsample = surface_require(render_surface[downsampleindex], render_output_width, render_output_height, false, surface_rgba8unorm);
		gpu_set_texrepeat(false)
		gpu_set_texfilter(false)
		surface_set_target(downsample)
		{
			draw_clear_alpha(c_black, 0)
			render_shader_obj = shader_map[?shader_ave_downsample]
			with (render_shader_obj)
			{
				shader_set(shader)
				render_set_uniform_vec2(e_uniform.SCREEN_SIZE, render_width, render_height)
				render_set_uniform(e_uniform.AVE_AMOUNT, max(render_width / render_output_width, render_height / render_output_height))
				render_set_uniform(e_uniform.GAMMA, render_gamma)
			}
			draw_surface_size(render_target, 0, 0, render_output_width, render_output_height)
			with (render_shader_obj)
				shader_clear()
		}
		surface_reset_target()
		gpu_set_texfilter(false)
		gpu_set_texrepeat(true)
		render_surface[downsampleindex] = downsample
		render_target = downsample
	}
	gpu_profile_frame(false)

	draw_set_color(render_prev_color)
	draw_set_alpha(render_prev_alpha)

	camera_apply(cam_window)

	if (benchmark_mode)
	{
		var elapsed, surfaceelapsed;
		elapsed = get_timer() - render_start_time
		surfaceelapsed = benchmark_surface_total_time - render_start_surface_time
		benchmark_render_total_time += elapsed - surfaceelapsed
	}

	return render_target
}
