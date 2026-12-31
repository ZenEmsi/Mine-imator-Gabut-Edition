/// @desc Updates randomization between samples.

function render_high_update_jitter()
{
	// Shift blue noise
	render_sample_noise_texture = render_get_noise_texture()
	var sampleidx = render_sample_current;
	render_sample_noise_phase = vec3(halton(sampleidx, 7), halton(sampleidx, 11), halton(sampleidx, 13))
	
	// Progressive AA
	render_high_update_aa_jitter()
	
	// Shadows
	if (render_ave_x)
	{
		if (render_sample_current > 0)
			render_sun_shadow_jitter = vec2(random_range(0.0, pi * 2), random_range(0.6, 1.4))
		else
			render_sun_shadow_jitter = vec2(0.0, 1.0)
	}

	if (render_shadows && !render_high_shadows_jitter_active() && project_render_shadows_blur_quality > 0 && render_sample_current > 0)
	{
		var pcsssamples, pcsskernel, diskangle;
		pcsssamples = array_length(render_pcss_kernel) / 2
		pcsskernel = render_generate_progressive_disk_samples(pcsssamples, render_sample_current)
		diskangle = frac(render_sample_current * .61803399) * pi * 2
		render_pcss_kernel_rotated = render_rotate_progressive_disk_samples(pcsskernel, diskangle)
	}
	else
		render_pcss_kernel_rotated = render_pcss_kernel
}
