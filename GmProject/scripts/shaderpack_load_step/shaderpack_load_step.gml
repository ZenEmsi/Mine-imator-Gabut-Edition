function shaderpack_load_step()
{
	if (project_render_shaderpack_load_stage = 0)
	{
		popup_loading.text = text_get("loading/shaderpack_read")
		popup_loading.progress = 0.25
		project_render_shaderpack_load_stage = 1
		if (shaderpack_prepare(project_render_shaderpack, project_render_shaderpack_profile, project_render_shaderpack_custom))
			popup_loading.load_wait = true
		else
		{
			var error_text = shaderpack_error()
			if (error_text = "")
				error_text = "Shaderpack could not be loaded. See latest.log for details."
			toast_new(e_toast.WARNING, error_text)
			load_next()
		}
		return
	}

	popup_loading.text = text_get("loading/shaderpack_compile")
	popup_loading.progress = 0.7
	if (shaderpack_compile())
	{
		project_render_shaderpack_ready = true
		shaderpack_apply_renderer_profile()
	}
	else
	{
		var error_text = shaderpack_error()
		if (error_text = "")
			error_text = "Shaderpack could not be compiled. See latest.log for details."
		toast_new(e_toast.WARNING, error_text)
	}

	load_next()
}

function shaderpack_apply_renderer_profile()
{
	if (renderer_edit = e_renderer.QUICK)
		return 0

	var shadowText = shaderpack_profile_option("SHADOW_QUALITY")
	var ssaoText = shaderpack_profile_option("SSAO_QUALI_DEFINE")
	var waterReflectText = shaderpack_profile_option("WATER_REFLECT_QUALITY")
	var blockReflectText = shaderpack_profile_option("BLOCK_REFLECT_QUALITY")
	var lightshaftText = shaderpack_profile_option("LIGHTSHAFT_QUALI_DEFINE")
	var coloredLightingText = shaderpack_profile_option("COLORED_LIGHTING")
	if (shadowText = "" && ssaoText = "" && waterReflectText = "" && blockReflectText = "" && lightshaftText = "" && coloredLightingText = "")
		return 0

	// Map the profile options supported by Mine-imator onto its renderer preset
	action_project_render_preset_edit_locked()
	var settings = render_preset_edit.renderer[renderer_edit]
	if (shadowText != "")
	{
		var shadowQuality = real(shadowText)
		settings.shadows = (shadowQuality >= 0)
		if (settings.shadows)
		{
			settings.shadows_sun_cascades = clamp(1 + ceil(shadowQuality * 0.5), 1, 3)
			settings.shadows_blur_quality = clamp(8 + round(shadowQuality * 8), 8, 64)
		}
	}
	if (ssaoText != "")
	{
		var ssaoQuality = real(ssaoText)
		settings.ssao = (ssaoQuality >= 0)
		settings.ssao_blur_passes = clamp(round(ssaoQuality), 0, 8)
	}
	if (renderer_edit = e_renderer.REALISTIC && (waterReflectText != "" || blockReflectText != ""))
	{
		var waterQuality = (waterReflectText = "" ? -1 : real(waterReflectText))
		var blockQuality = (blockReflectText = "" ? -1 : real(blockReflectText))
		settings.reflections = (max(waterQuality, blockQuality) > 0)
	}
	if (renderer_edit = e_renderer.REALISTIC && coloredLightingText != "")
		settings.indirect = (real(coloredLightingText) > 0)
	if (lightshaftText != "")
	{
		var lightshaftQuality = real(lightshaftText)
		project_render_godray_step = clamp(16 + round(lightshaftQuality * 28), 8, 128)
	}
	render_apply_settings(render_preset_edit, renderer_edit)
	render_samples = -1
	project_changed = true
	return 0
}
