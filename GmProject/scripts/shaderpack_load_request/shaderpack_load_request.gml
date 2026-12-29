function shaderpack_load_request()
{
	project_render_shaderpack_ready = false
	project_render_shaderpack_pending = (project_render_shaderpack != "")
	if (!project_render_shaderpack_pending)
		return

	if (!load_active() && ds_priority_size(load_queue) = 0)
		shaderpack_load_start()
}
