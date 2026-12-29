function menu_quality_settings()
{
	// Render pass preview
	draw_set_font(font_label)
	content_capwid = max(176, text_max_width("view/renderer/pass") + 16)
	content_text = text_get("view/renderer/pass/" + render_pass_list[|project_render_pass])
	
	tab_control_menu()
	draw_button_menu("view/renderer/pass", e_menu.LIST, dx, dy, dw, 24, project_render_pass, content_text, action_project_render_pass)
	tab_next()

	// Shaderpack post-processing adapter
	var shaderpack_text = (project_render_shaderpack = "" ? text_get("view/renderer/shaderpack/none") : filename_name(project_render_shaderpack))
	draw_button_menu("view/renderer/shaderpack", e_menu.LIST, dx, dy, dw, 24, project_render_shaderpack != "", shaderpack_text, action_project_render_shaderpack)
	tab_next()
	if (project_render_shaderpack != "")
	{
		var profile_text = (project_render_shaderpack_profile = "" ? text_get("view/renderer/shaderpack/default_profile") : project_render_shaderpack_profile)
		draw_button_menu("view/renderer/shaderpack/profile", e_menu.LIST, dx, dy, dw, 24, project_render_shaderpack_profile, profile_text, action_project_render_shaderpack_profile)
		tab_next()
	}
	
	settings_menu_w = (content_capwid + 24)
}
