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
		project_render_shaderpack_ready = true
	else
	{
		var error_text = shaderpack_error()
		if (error_text = "")
			error_text = "Shaderpack could not be compiled. See latest.log for details."
		toast_new(e_toast.WARNING, error_text)
	}

	load_next()
}
