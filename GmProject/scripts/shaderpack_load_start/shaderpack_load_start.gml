function shaderpack_load_start()
{
	project_render_shaderpack_pending = false
	project_render_shaderpack_load_stage = 0
	popup_current = popup_loading
	popup_ani = 0
	popup_ani_type = "show"
	window_busy = "popup/loading"
	with (popup_loading)
	{
		load_amount = 1
		load_object = app
		load_script = shaderpack_load_step
		load_wait = false
		progress = 0
		caption = text_get("loading/shaderpack")
		text = filename_name(project_render_shaderpack)
	}
}
