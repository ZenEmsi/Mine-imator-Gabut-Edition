function action_project_render_shaderpack_profile(profile)
{
	if (profile = "@import")
	{
		var file = file_dialog_open("Minecraft shader settings|*.txt", "", project_folder, "Import Minecraft shader settings")
		if (file = "")
			return

		var settings = shaderpack_read_profile(file)
		if (settings = "")
		{
			toast_new(e_toast.WARNING, text_get("loading/shaderpack_profile_failed"))
			return
		}
		project_render_shaderpack_profile = "Custom"
		project_render_shaderpack_custom = settings
	}
	else
	{
		project_render_shaderpack_profile = profile
		if (profile != "Custom")
			project_render_shaderpack_custom = ""
	}

	project_changed = true
	shaderpack_load_request()
}
