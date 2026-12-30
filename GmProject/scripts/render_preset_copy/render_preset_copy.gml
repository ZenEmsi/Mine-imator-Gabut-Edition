/// @desc Copies the selected settings into the given preset.

function render_preset_copy(to, allsettings = false)
{
	var fromset, toset;

	if (has_standard || allsettings)
	{
		fromset = renderer[e_renderer.STANDARD]
		toset = to.renderer[e_renderer.STANDARD]
		to.has_standard = has_standard
		toset.ssao = fromset.ssao
		toset.ssao_blur_passes = fromset.ssao_blur_passes
		toset.shadows = fromset.shadows
		toset.shadows_blur_quality = fromset.shadows_blur_quality
		toset.shadows_sun_cascades = fromset.shadows_sun_cascades
		toset.shadows_sun_buffer_size = fromset.shadows_sun_buffer_size
		toset.shadows_spot_buffer_size = fromset.shadows_spot_buffer_size
		toset.shadows_point_buffer_size = fromset.shadows_point_buffer_size
		toset.glow = fromset.glow
		toset.aa = fromset.aa
		toset.aa_power = fromset.aa_power
		toset.dof_quality = fromset.dof_quality
		toset.dof_realistic_blur = fromset.dof_realistic_blur
		toset.motion_blur_quality = fromset.motion_blur_quality
	}
	
	if (has_realistic || allsettings)
	{
		fromset = renderer[e_renderer.REALISTIC]
		toset = to.renderer[e_renderer.REALISTIC]
		to.has_realistic = has_realistic
		toset.ave_x = fromset.ave_x
		toset.ave_supersampling = fromset.ave_supersampling
		toset.ave_denoise = fromset.ave_denoise
		toset.ave_ghost = fromset.ave_ghost
		toset.ave_probe = fromset.ave_probe
		toset.ave_smaa = fromset.ave_smaa
		toset.ave_sss_quality = fromset.ave_sss_quality
		toset.ave_skip_sky = fromset.ave_skip_sky
		toset.ave_skip_fog = fromset.ave_skip_fog
		toset.ave_fast = fromset.ave_fast
		toset.ave_dof_glow = fromset.ave_dof_glow
		toset.ave_absorption = fromset.ave_absorption
		toset.ave_strength = fromset.ave_strength
		toset.ave_sharpness = fromset.ave_sharpness
		toset.ave_desat = fromset.ave_desat
		toset.ave_color = fromset.ave_color
		toset.ave_highlight = fromset.ave_highlight
		toset.ave_high_strength = fromset.ave_high_strength
		toset.ave_high_sharp = fromset.ave_high_sharp
		toset.ave_high_color = fromset.ave_high_color
		toset.ave_ghost_limit = fromset.ave_ghost_limit
		toset.ave_filter = fromset.ave_filter
		toset.ave_stride = fromset.ave_stride
		toset.ave_contact = fromset.ave_contact
		toset.ave_smooth = fromset.ave_smooth
		toset.ave_ao_taps = fromset.ave_ao_taps
		toset.ave_blur_taps = fromset.ave_blur_taps
		toset.ave_occlusion = fromset.ave_occlusion
		toset.ave_mix_high = fromset.ave_mix_high
		toset.ave_bias = fromset.ave_bias
		toset.samples = fromset.samples
		toset.ssao = fromset.ssao
		toset.ssao_blur_passes = fromset.ssao_blur_passes
		toset.shadows = fromset.shadows
		toset.shadows_blur_quality = fromset.shadows_blur_quality
		toset.shadows_sun_cascades = fromset.shadows_sun_cascades
		toset.shadows_sun_buffer_size = fromset.shadows_sun_buffer_size
		toset.shadows_spot_buffer_size = fromset.shadows_spot_buffer_size
		toset.shadows_point_buffer_size = fromset.shadows_point_buffer_size
		toset.shadows_jittered = fromset.shadows_jittered
		toset.shadows_transparent = fromset.shadows_transparent
		toset.subsurface_samples = fromset.subsurface_samples
		toset.indirect = fromset.indirect
		toset.indirect_precision = fromset.indirect_precision
		toset.indirect_resolution = fromset.indirect_resolution
		toset.indirect_bounces = fromset.indirect_bounces
		toset.reflections = fromset.reflections
		toset.reflections_precision = fromset.reflections_precision
		toset.reflections_resolution = fromset.reflections_resolution
		toset.reflections_bounces = fromset.reflections_bounces
		toset.glow = fromset.glow
		toset.aa = fromset.aa
		toset.aa_mode = fromset.aa_mode
		toset.aa_power = fromset.aa_power
		toset.dof_quality = fromset.dof_quality
	}
	
	if (has_fx || allsettings)
	{
		to.has_fx = has_fx
		to.ssao_radius = ssao_radius
		to.ssao_power = ssao_power
		to.ssao_color = ssao_color
		to.ssao_always_visible = ssao_always_visible
		to.glow_radius = glow_radius
		to.glow_intensity = glow_intensity
		to.glint_speed = glint_speed
		to.glint_strength = glint_strength
		to.tonemapper = tonemapper
		to.exposure = exposure
		to.gamma = gamma
		to.godraystep = godraystep

		fromset = renderer[e_renderer.STANDARD]
		toset = to.renderer[e_renderer.STANDARD]
		toset.shadows_blur_size = fromset.shadows_blur_size

		fromset = renderer[e_renderer.REALISTIC]
		toset = to.renderer[e_renderer.REALISTIC]
		toset.subsurface_backlight_spread = fromset.subsurface_backlight_spread
		toset.subsurface_backlight_strength = fromset.subsurface_backlight_strength
		toset.subsurface_bright_backlight = fromset.subsurface_bright_backlight
		toset.indirect_blur_radius = fromset.indirect_blur_radius
		toset.indirect_strength = fromset.indirect_strength
		toset.reflections_thickness = fromset.reflections_thickness
		toset.reflections_fade_amount = fromset.reflections_fade_amount
	}

	if (has_graphics || allsettings)
	{
		to.has_graphics = has_graphics
		to.render_distance = render_distance
		to.texture_filtering = texture_filtering
		to.transparent_block_texture_filtering = transparent_block_texture_filtering
		to.texture_filtering_level = texture_filtering_level
		to.bend_style = bend_style
		to.opaque_leaves = opaque_leaves
		to.liquid_animation = liquid_animation
		to.alpha_mode = alpha_mode
	}

	if (has_materials || allsettings)
	{
		to.has_materials = has_materials
		to.block_emissive = block_emissive
		to.block_subsurface = block_subsurface
		to.water_reflections = water_reflections
		to.water_roughness = water_roughness
		to.water_wave_strength = water_wave_strength
		to.water_wave_speed = water_wave_speed
		to.water_wave_scale = water_wave_scale
		to.water_wave_detail = water_wave_detail
		to.material_maps = material_maps
	}
}
