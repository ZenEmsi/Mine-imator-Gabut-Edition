function project_save_render()
{
	json_save_object_start("render")
		json_save_var("render_godray_step", project_render_godray_step)
		json_save_var_bool("render_effects_last", project_render_effects_last)
		json_save_var("render_ssao_ratio", project_render_ssao_ratio)
		json_save_var("render_ssao_ratio_balance", project_render_ssao_ratio_balance)
		json_save_var("shaderpack", project_render_shaderpack)
		json_save_var("shaderpack_profile", project_render_shaderpack_profile)
		json_save_var("shaderpack_custom", project_render_shaderpack_custom)
		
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
