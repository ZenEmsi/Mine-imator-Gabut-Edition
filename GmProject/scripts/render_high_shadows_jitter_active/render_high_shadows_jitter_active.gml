/// @desc Returns whether jittered shadows will be accumulated across multiple samples.

function render_high_shadows_jitter_active()
{
	return (
		app.project_render_shadows_jittered && render_use_samples &&
		renderer_current = e_renderer.REALISTIC && app.project_render_samples > 1 &&
		!render_pass && !app.place_build
	)
}
