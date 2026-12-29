function action_project_render_engine(engine)
{
	var targetrenderer, enableavex;
	targetrenderer = engine = e_renderer.AVEX ? e_renderer.REALISTIC : engine
	enableavex = engine = e_renderer.AVEX

	action_project_renderer(targetrenderer)
	if (renderer_edit != targetrenderer || targetrenderer != e_renderer.REALISTIC)
		return 0

	render_preset_edit = render_preset_map[?project_render_preset[e_renderer.REALISTIC]]
	if (render_preset_edit.renderer[e_renderer.REALISTIC].ave_x != enableavex)
		action_project_render_ave_x(enableavex)
}
