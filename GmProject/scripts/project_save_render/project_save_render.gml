function project_save_render()
{
	json_save_object_start("render")
		json_save_var("render_godray_step", project_render_godray_step)
		json_save_var_bool("render_outline", project_render_outline)
		json_save_var("render_outline_outer", project_render_outline_outer)
		json_save_var("render_outline_inner", project_render_outline_inner)
		json_save_var_color("render_outline_color", project_render_outline_color)
		
		// Standard renderer performance settings
		with (render_preset_map[?project_render_preset[e_renderer.STANDARD]])
			render_preset_save_settings(e_renderer.STANDARD)

		// Realistic renderer performance settings
		with (render_preset_map[?project_render_preset[e_renderer.REALISTIC]])
			render_preset_save_settings(e_renderer.REALISTIC)
		
		// Project settings
		project_save_render_specialeffects()
		project_save_render_graphics()
		project_save_render_materials()
		
	json_save_object_done()
}
