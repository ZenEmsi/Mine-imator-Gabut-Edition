/// @arg tonemap
/// @arg source
/// @arg strength
/// @arg target

function render_high_samples_unpack(tonemap, source, strength, target)
{
	surface_set_target(target)
	{
		draw_clear_alpha(c_black, 0)
		
		render_shader_obj = shader_map[?shader_high_samples_unpack]
		with (render_shader_obj)
		{
			shader_set(shader)
			shader_high_samples_unpack_set(tonemap, source, strength)
		}

		gpu_set_blendmode_ext(bm_one, bm_zero)
		draw_blank(0, 0, render_width, render_height)
		gpu_set_blendmode(bm_normal)

		with (render_shader_obj)
			shader_clear()
	}
	surface_reset_target()
}
