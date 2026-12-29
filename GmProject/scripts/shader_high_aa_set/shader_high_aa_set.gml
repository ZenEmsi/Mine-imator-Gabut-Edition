function shader_high_aa_set()
{
	render_set_uniform_int(e_uniform.AVE_X, render_ave_x && render_ave_smaa)
	render_set_uniform_vec2(e_uniform.SCREEN_SIZE, render_width, render_height)
	render_set_uniform(e_uniform.POWER, render_ave_smaa ? render_ave_settings.ave_smooth : (renderer_current = e_renderer.QUICK ? 1 : app.project_render_aa_power))
}
