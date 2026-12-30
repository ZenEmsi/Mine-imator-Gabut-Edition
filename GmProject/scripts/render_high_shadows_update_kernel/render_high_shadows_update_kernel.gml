/// @desc Updates the PCSS sample kernel for the active renderer, returns whether the quality changed.

function render_high_shadows_update_kernel()
{
	var shadowquality, qualitychanged;
	// BLUDS retains spatial PCSS filtering while temporal light jitter reduces residual aliasing.
	shadowquality = (render_high_shadows_jitter_active() && !render_ave_x) ? 0 : clamp(floor(app.project_render_shadows_blur_quality), 0, 64)
	qualitychanged = (shadowquality != render_pcss_quality_prev || render_ave_x != render_pcss_ave_prev)
	
	if (qualitychanged)
	{
		var blockersamples = clamp(floor((shadowquality + 1) / 2), 4, 16);
		render_pcss_ave_prev = render_ave_x
		var tapcount = max(shadowquality, blockersamples);
		if (render_ave_x)
		{
			// Generate once per quality change. The usual per-sample rotation still applies.
			render_pcss_kernel = array_create(tapcount * 2, 0)
			for (var i = 0; i < tapcount; i++)
			{
				var radius = sqrt((i + 0.5) / tapcount);
				var angle = i * 2.39996323;
				render_pcss_kernel[i * 2] = radius * cos(angle)
				render_pcss_kernel[i * 2 + 1] = radius * sin(angle)
			}
		}
		else
			render_pcss_kernel = render_generate_progressive_disk_samples(tapcount, 0)
		render_pcss_quality_prev = shadowquality
	}

	return qualitychanged
}
