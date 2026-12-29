function shader_high_indirect_blur_set(axis = 0)
{
	render_set_uniform(e_uniform.AVE_AMOUNT, render_ave_x ? render_ave_settings.ave_filter : 1)
	render_set_uniform_int(e_uniform.SAMPLE_AMOUNT, render_ave_x ? clamp(round(render_ave_settings.ave_blur_taps), 1, 27) : 16)
	render_set_uniform_int(e_uniform.AVE_X, render_ave_x ? 1 + axis : 0)
	texture_set_stage(sampler_handle[e_sampler.MASK], surface_get_texture(render_surface_mask))
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.MASK], false)

	texture_set_stage(sampler_handle[e_sampler.DEPTH_BUFFER], surface_get_texture(render_surface_depth))
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.DEPTH_BUFFER], false)
	
	texture_set_stage(sampler_handle[e_sampler.NORMAL_BUFFER], surface_get_texture(render_surface_normal))
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.NORMAL_BUFFER], false)
	
	texture_set_stage(sampler_handle[e_sampler.NOISE_BUFFER], surface_get_texture(render_sample_noise_texture))
	gpu_set_texrepeat_ext(sampler_handle[e_sampler.NOISE_BUFFER], true)
	gpu_set_texfilter_ext(sampler_handle[e_sampler.NOISE_BUFFER], false)
	
	render_set_uniform(e_uniform.NOISE_SIZE, render_sample_noise_size)
	render_set_uniform(e_uniform.NEAR, depth_near)
	render_set_uniform(e_uniform.FAR, depth_far)
	render_set_uniform(e_uniform.PROJ_MATRIX_INV, matrix_inverse_ext(proj_matrix))
	render_set_uniform_vec2(e_uniform.SCREEN_SIZE, render_width, render_height)
	render_set_uniform(e_uniform.SAMPLES, render_samples)
	render_set_uniform(e_uniform.BLUR_SIZE, app.project_render_indirect_blur_radius)
}
