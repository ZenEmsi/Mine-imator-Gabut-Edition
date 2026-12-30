function action_project_render_samples(value, add)
{
	action_project_render_preset_edit_locked()

	var settings, samples;
	settings = render_preset_edit.renderer[renderer_edit]
	samples = settings.samples
	
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_samples, samples, samples * add + value, true)
	
	settings.samples = samples * add + value
	
	if (settings.samples < samples)
		render_samples = -1
}

function action_project_render_effects_last(enabled)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_effects_last, project_render_effects_last, enabled, true)
	
	project_render_effects_last = enabled
	render_samples = -1
}

function action_project_render_ave_x(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_x, settings.ave_x, enabled, true)
	settings.ave_x = enabled
	render_samples = -1
}

function action_project_render_ave_supersampling(scale)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_supersampling, settings.ave_supersampling, scale, true)
	settings.ave_supersampling = scale
	render_samples = -1
}

function action_project_render_ave_denoise(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_denoise, settings.ave_denoise, enabled, true)
	settings.ave_denoise = enabled
	render_samples = -1
}

function action_project_render_ave_ghost(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_ghost, settings.ave_ghost, enabled, true)
	settings.ave_ghost = enabled
	render_samples = -1
}

function action_project_render_ave_probe(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_probe, settings.ave_probe, enabled, true)
	settings.ave_probe = enabled
	render_samples = -1
}

function action_project_render_ave_smaa(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_smaa, settings.ave_smaa, enabled, true)
	settings.ave_smaa = enabled
	render_samples = -1
}

function action_project_render_ave_sss_quality(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_sss_quality, settings.ave_sss_quality, enabled, true)
	settings.ave_sss_quality = enabled
	render_samples = -1
}

function action_project_render_ave_skip_sky(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_skip_sky, settings.ave_skip_sky, enabled, true)
	settings.ave_skip_sky = enabled
	render_samples = -1
}

function action_project_render_ave_skip_fog(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_skip_fog, settings.ave_skip_fog, enabled, true)
	settings.ave_skip_fog = enabled
	render_samples = -1
}

function action_project_render_ave_fast(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_fast, settings.ave_fast, enabled, true)
	settings.ave_fast = enabled
	render_samples = -1
}

function action_project_render_ave_dof_glow(enabled)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_dof_glow, settings.ave_dof_glow, enabled, true)
	settings.ave_dof_glow = enabled
	render_samples = -1
}

function action_project_render_ave_absorption(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_absorption * add + value, 0, 0.95);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_absorption, settings.ave_absorption, nextval, true)
	settings.ave_absorption = nextval
	render_samples = -1
}

function action_project_render_ave_strength(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_strength * add + value, 0, 5);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_strength, settings.ave_strength, nextval, true)
	settings.ave_strength = nextval
	render_samples = -1
}

function action_project_render_ave_sharpness(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_sharpness * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_sharpness, settings.ave_sharpness, nextval, true)
	settings.ave_sharpness = nextval
	render_samples = -1
}

function action_project_render_ave_desat(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_desat * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_desat, settings.ave_desat, nextval, true)
	settings.ave_desat = nextval
	render_samples = -1
}

function action_project_render_ave_color(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_color * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_color, settings.ave_color, nextval, true)
	settings.ave_color = nextval
	render_samples = -1
}

function action_project_render_ave_highlight(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_highlight * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_highlight, settings.ave_highlight, nextval, true)
	settings.ave_highlight = nextval
	render_samples = -1
}

function action_project_render_ave_high_strength(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_high_strength * add + value, 0, 5);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_high_strength, settings.ave_high_strength, nextval, true)
	settings.ave_high_strength = nextval
	render_samples = -1
}

function action_project_render_ave_high_sharp(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_high_sharp * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_high_sharp, settings.ave_high_sharp, nextval, true)
	settings.ave_high_sharp = nextval
	render_samples = -1
}

function action_project_render_ave_high_color(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_high_color * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_high_color, settings.ave_high_color, nextval, true)
	settings.ave_high_color = nextval
	render_samples = -1
}

function action_project_render_ave_ghost_limit(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_ghost_limit * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_ghost_limit, settings.ave_ghost_limit, nextval, true)
	settings.ave_ghost_limit = nextval
	render_samples = -1
}

function action_project_render_ave_filter(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_filter * add + value, 0, 2);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_filter, settings.ave_filter, nextval, true)
	settings.ave_filter = nextval
	render_samples = -1
}

function action_project_render_ave_stride(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_stride * add + value, 0, 32);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_stride, settings.ave_stride, nextval, true)
	settings.ave_stride = nextval
	render_samples = -1
}

function action_project_render_ave_contact(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_contact * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_contact, settings.ave_contact, nextval, true)
	settings.ave_contact = nextval
	render_samples = -1
}

function action_project_render_ave_smooth(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_smooth * add + value, 0, 2);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_smooth, settings.ave_smooth, nextval, true)
	settings.ave_smooth = nextval
	render_samples = -1
}

function action_project_render_ave_ao_taps(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_ao_taps * add + value, 8, 256);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_ao_taps, settings.ave_ao_taps, nextval, true)
	settings.ave_ao_taps = nextval
	render_samples = -1
}

function action_project_render_ave_blur_taps(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_blur_taps * add + value, 0, 27);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_blur_taps, settings.ave_blur_taps, nextval, true)
	settings.ave_blur_taps = nextval
	render_samples = -1
}

function action_project_render_ave_occlusion(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_occlusion * add + value, 0, 100000);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_occlusion, settings.ave_occlusion, nextval, true)
	settings.ave_occlusion = nextval
	render_samples = -1
}

function action_project_render_ave_mix_high(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_mix_high * add + value, 0, 1);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_mix_high, settings.ave_mix_high, nextval, true)
	settings.ave_mix_high = nextval
	render_samples = -1
}

function action_project_render_ave_bias(value, add)
{
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[e_renderer.REALISTIC];
	var nextval = clamp(settings.ave_bias * add + value, 0, 5);
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_ave_bias, settings.ave_bias, nextval, true)
	settings.ave_bias = nextval
	render_samples = -1
}
