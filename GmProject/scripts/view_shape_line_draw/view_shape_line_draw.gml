function view_shape_line_draw(point1, point2)
{
	// Primitives are never culled, changing it here would draw every line on its own
	draw_line_width(point1[@ X], point1[@ Y], point2[@ X], point2[@ Y], 2)
}
