function render_preset_save_settings(renderer)
{
	if (renderer = e_renderer.STANDARD && has_standard)
	{
		var set = self.renderer[renderer];
		json_save_object_start("standard")
		
			json_save_var_bool("ssao", set.ssao)
			json_save_var("ssao_blur_passes", set.ssao_blur_passes)
			json_save_var_bool("shadows", set.shadows)
			json_save_var("shadows_blur_quality", set.shadows_blur_quality)
			json_save_var("shadows_sun_cascades", set.shadows_sun_cascades)
			json_save_var("shadows_sun_buffer_size", set.shadows_sun_buffer_size)
			json_save_var("shadows_spot_buffer_size", set.shadows_spot_buffer_size)
			json_save_var("shadows_point_buffer_size", set.shadows_point_buffer_size)
			json_save_var_bool("glow", set.glow)
			json_save_var_bool("aa", set.aa)
			json_save_var("aa_power", set.aa_power)
			json_save_var("dof_quality", set.dof_quality)
			json_save_var_bool("dof_realistic_blur", set.dof_realistic_blur)
			json_save_var("motion_blur_quality", set.motion_blur_quality)
		
		json_save_object_done()
	}

	if (renderer = e_renderer.REALISTIC && has_realistic)
	{
		var set = self.renderer[renderer];
		json_save_object_start("realistic")
		
			json_save_var_bool("ave_x", set.ave_x)
			json_save_var("ave_supersampling", set.ave_supersampling)
			json_save_var_bool("ave_denoise", set.ave_denoise)
			json_save_var_bool("ave_ghost", set.ave_ghost)
			json_save_var_bool("ave_probe", set.ave_probe)
			json_save_var_bool("ave_smaa", set.ave_smaa)
			json_save_var_bool("ave_sss_quality", set.ave_sss_quality)
			json_save_var_bool("ave_skip_sky", set.ave_skip_sky)
			json_save_var_bool("ave_skip_fog", set.ave_skip_fog)
			json_save_var_bool("ave_fast", set.ave_fast)
			json_save_var_bool("ave_dof_glow", set.ave_dof_glow)
			json_save_var("ave_absorption", set.ave_absorption)
			json_save_var("ave_strength", set.ave_strength)
			json_save_var("ave_sharpness", set.ave_sharpness)
			json_save_var("ave_desat", set.ave_desat)
			json_save_var("ave_color", set.ave_color)
			json_save_var("ave_highlight", set.ave_highlight)
			json_save_var("ave_high_strength", set.ave_high_strength)
			json_save_var("ave_high_sharp", set.ave_high_sharp)
			json_save_var("ave_high_color", set.ave_high_color)
			json_save_var("ave_ghost_limit", set.ave_ghost_limit)
			json_save_var("ave_filter", set.ave_filter)
			json_save_var("ave_stride", set.ave_stride)
			json_save_var("ave_contact", set.ave_contact)
			json_save_var("ave_smooth", set.ave_smooth)
			json_save_var("ave_ao_taps", set.ave_ao_taps)
			json_save_var("ave_blur_taps", set.ave_blur_taps)
			json_save_var("ave_occlusion", set.ave_occlusion)
			json_save_var("ave_mix_high", set.ave_mix_high)
			json_save_var("ave_bias", set.ave_bias)
			json_save_var("samples", set.samples)
			json_save_var_bool("ssao", set.ssao)
			json_save_var("ssao_blur_passes", set.ssao_blur_passes)
			json_save_var_bool("shadows", set.shadows)
			json_save_var("shadows_blur_quality", set.shadows_blur_quality)
			json_save_var("shadows_sun_cascades", set.shadows_sun_cascades)
			json_save_var("shadows_sun_buffer_size", set.shadows_sun_buffer_size)
			json_save_var("shadows_spot_buffer_size", set.shadows_spot_buffer_size)
			json_save_var("shadows_point_buffer_size", set.shadows_point_buffer_size)
			json_save_var_bool("shadows_jittered", set.shadows_jittered)
			json_save_var_bool("shadows_transparent", set.shadows_transparent)
			json_save_var("subsurface_samples", set.subsurface_samples)
			json_save_var_bool("indirect", set.indirect)
			json_save_var("indirect_precision", set.indirect_precision)
			json_save_var("indirect_resolution", set.indirect_resolution)
			json_save_var("indirect_bounces", set.indirect_bounces)
			json_save_var_bool("reflections", set.reflections)
			json_save_var("reflections_precision", set.reflections_precision)
			json_save_var("reflections_resolution", set.reflections_resolution)
			json_save_var("reflections_bounces", set.reflections_bounces)
			json_save_var_bool("glow", set.glow)
			json_save_var_bool("aa", set.aa)
			json_save_var("aa_mode", set.aa_mode)
			json_save_var("aa_power", set.aa_power)
			json_save_var("dof_quality", set.dof_quality)
		
		json_save_object_done()
	}

	if (renderer = e_renderer.COMMON)
	{
		if (has_fx)
		{
			json_save_object_start("specialeffects")
		
				json_save_var("ssao_radius", ssao_radius)
				json_save_var("ssao_power", ssao_power)
				json_save_var_color("ssao_color", ssao_color)
				json_save_var_bool("ssao_always_visible", ssao_always_visible)
				json_save_var("glow_radius", glow_radius)
				json_save_var("glow_intensity", glow_intensity)
				json_save_var("glint_speed", glint_speed)
				json_save_var("glint_strength", glint_strength)
				json_save_var("tonemapper", tonemapper)
				json_save_var("exposure", exposure)
				json_save_var("gamma", gamma)
				json_save_var("godraystep", godraystep)

				var set = self.renderer[e_renderer.STANDARD];
				json_save_var("shadows_blur_size", set.shadows_blur_size)

				set = self.renderer[e_renderer.REALISTIC]
				json_save_var("subsurface_backlight_spread", set.subsurface_backlight_spread)
				json_save_var("subsurface_backlight_strength", set.subsurface_backlight_strength)
				json_save_var_bool("subsurface_bright_backlight", set.subsurface_bright_backlight)
				json_save_var("indirect_blur_radius", set.indirect_blur_radius)
				json_save_var("indirect_strength", set.indirect_strength)
				json_save_var("reflections_fade_amount", set.reflections_fade_amount)
				json_save_var("reflections_thickness", set.reflections_thickness)
			
			json_save_object_done()
		}

		if (has_graphics)
		{
			json_save_object_start("graphics")
			
				json_save_var("render_distance", render_distance)
				json_save_var_bool("texture_filtering", texture_filtering)
				json_save_var_bool("transparent_block_texture_filtering", transparent_block_texture_filtering)
				json_save_var("texture_filtering_level", texture_filtering_level)
				json_save_var("bend_style", bend_style)
				json_save_var_bool("opaque_leaves", opaque_leaves)
				json_save_var_bool("liquid_animation", liquid_animation)
				json_save_var("render_alpha_mode", alpha_mode)
			
			json_save_object_done()
		}

		if (has_materials)
		{
			json_save_object_start("materials")
			
				json_save_var("block_emissive", block_emissive)
				json_save_var("block_subsurface", block_subsurface)
				json_save_var_bool("water_reflections", water_reflections)
				json_save_var("water_roughness", water_roughness)
				json_save_var("water_wave_strength", water_wave_strength)
				json_save_var("water_wave_speed", water_wave_speed)
				json_save_var("water_wave_scale", water_wave_scale)
				json_save_var("water_wave_detail", water_wave_detail)
				json_save_var_bool("material_maps", material_maps)
			
			json_save_object_done()
		}
	}
}
