/// @arg width
/// @arg height

function shader_high_ssao_set(wid, hei)
{
	texture_set_stage(sampler_handle[e_sampler.DEPTH_BUFFER], surface_get_texture(render_surface_depth))
	texture_set_stage(sampler_handle[e_sampler.NORMAL_BUFFER], surface_get_texture(render_surface_normal))
	texture_set_stage(sampler_handle[e_sampler.MATERIAL_BUFFER], surface_get_texture(render_surface_material))
	texture_set_stage(sampler_handle[e_sampler.NOISE_BUFFER], surface_get_texture(render_sample_noise_texture))
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.DEPTH_BUFFER], false)
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.NORMAL_BUFFER], false)
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.MATERIAL_BUFFER], false)
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.NOISE_BUFFER], true)
	gpu_set_texfilter_ext(sampler_handle[e_sampler.NOISE_BUFFER], false)
	
	render_set_uniform(e_uniform.NEAR, depth_near)
	render_set_uniform(e_uniform.FAR, depth_far)
	render_set_uniform(e_uniform.PROJ_MATRIX, proj_matrix)
	render_set_uniform(e_uniform.PROJ_MATRIX_INV, matrix_inverse_ext(proj_matrix))
	render_set_uniform_vec2(e_uniform.SCREEN_SIZE, wid, hei)
	render_set_uniform(e_uniform.NOISE_SIZE, render_sample_noise_size)
	
	if (render_ave_x)
	{
		// Keep the effective shader sample count in sync with the AVE-X control
		// and shader array. The previous 64-tap cap made higher UI/preset values inert.
		var taps = clamp(round(render_ave_settings.ave_ao_taps / 2) * 2, 8, 256);
		render_set_uniform_int(e_uniform.SAMPLE_AMOUNT, taps)
		if (array_length(render_ave_kernel) != taps * 3)
			render_ave_kernel = render_generate_sample_kernel(taps)
		render_set_uniform(e_uniform.KERNEL, render_ave_kernel)
	}
	else
		render_set_uniform(e_uniform.KERNEL, render_ssao_kernel)
	render_set_uniform(e_uniform.RADIUS, render_ave_x ? app.project_render_ssao_radius * 2.0 : app.project_render_ssao_radius)
	render_set_uniform(e_uniform.SSAO_RATIO, app.project_render_ssao_ratio)
	render_set_uniform(e_uniform.SSAO_RATIO_BALANCE, render_ave_x ? render_ave_settings.ave_contact : app.project_render_ssao_ratio_balance)
	render_set_uniform(e_uniform.POWER, render_ave_x ? app.project_render_ssao_power * 5.0 : app.project_render_ssao_power)
	render_set_uniform_color(e_uniform.COLOR, app.project_render_ssao_color, 1)
}
