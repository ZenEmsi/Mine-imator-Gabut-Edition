function render_fx_black_lines(prevsurf)
{
	var resultsurf = render_high_get_apply_surface();
	var size = render_width * 3;
	// Size is the combined fraction of the frame covered by both bars. At 100%
	// each bar reaches the center, so no strip of the image remains visible.
	var bar_thickness = clamp(render_camera_effects[e_value.CAM_FX_BLACK_LINES_SIZE], 0, 1) * render_height * 0.5;
	var half_thickness = bar_thickness * 0.5 + ((render_post_kernel - 1) / (render_height / 5));
	var center_x = render_width * 0.5;
	var center_y = render_height * 0.5 + render_camera_effects[e_value.CAM_FX_BLACK_LINES_OFFSET_Y] * render_height;
	var angle = render_camera_effects[e_value.CAM_FX_BLACK_LINES_ROTATION];
	var co = dcos(angle);
	var si = dsin(angle);
	var col = render_camera_effects[e_value.CAM_FX_BLACK_LINES_COLOR];

	surface_set_target(resultsurf)
	{
		draw_clear_alpha(c_black, 0)
		draw_surface_exists(prevsurf, 0, 0)
		draw_set_color(col)
		for (var side = -1; side <= 1; side += 2)
		{
			var y = side * (render_height * 0.5 - bar_thickness * 0.5);
			var x1 = -size, y1 = y - half_thickness;
			var x2 = size, y2 = y - half_thickness;
			var x3 = size, y3 = y + half_thickness;
			var x4 = -size, y4 = y + half_thickness;
			var p1x = center_x + x1 * co - y1 * si;
			var p1y = center_y + x1 * si + y1 * co;
			var p2x = center_x + x2 * co - y2 * si;
			var p2y = center_y + x2 * si + y2 * co;
			var p3x = center_x + x3 * co - y3 * si;
			var p3y = center_y + x3 * si + y3 * co;
			var p4x = center_x + x4 * co - y4 * si;
			var p4y = center_y + x4 * si + y4 * co;
			draw_primitive_begin(pr_trianglestrip)
			draw_vertex(p1x, p1y)
			draw_vertex(p2x, p2y)
			draw_vertex(p4x, p4y)
			draw_vertex(p3x, p3y)
			draw_primitive_end()
		}
		draw_set_color(c_white)
	}
	surface_reset_target()
	return resultsurf
}
