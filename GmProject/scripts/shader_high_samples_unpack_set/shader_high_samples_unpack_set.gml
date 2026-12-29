function shader_high_samples_unpack_set(tonemap, source, strength)
{
	texture_set_stage(sampler_handle[e_sampler.SAMPLES], surface_get_texture(source))
	render_set_uniform(e_uniform.SAMPLES_STRENGTH, strength)
	render_set_uniform_int(e_uniform.RENDER_BACKGROUND, render_background)

	if (tonemap)
		shader_tonemap_set()
	else
		render_set_uniform_int(e_uniform.TONEMAPPER, -1)
}
