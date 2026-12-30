function action_project_render_shaderpack(choice)
{
	if (choice = 0)
	{
		project_render_shaderpack = ""
		project_render_shaderpack_ready = false
		project_render_shaderpack_pending = false
		project_render_shaderpack_custom = ""
		project_changed = true
		return
	}

	var file = ""
	if (choice = 2)
		file = get_existing_directory(project_folder, "Select shaderpack folder")
	else
		file = file_dialog_open("Shader packs|*.zip", filename_name(project_render_shaderpack), project_folder, "Select Iris / OptiFine shaderpack ZIP")
	if (file != "")
	{
		project_render_shaderpack = file
		project_render_shaderpack_ready = false
		project_render_shaderpack_profile = ""
		project_render_shaderpack_custom = ""
		project_changed = true
		shaderpack_load_request()
	}
}
