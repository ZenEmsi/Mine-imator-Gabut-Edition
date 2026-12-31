function tl_path_offset_get_position(path, offset)
{
	var t, points;
	points = array_length(path.path_table) - 1
	t = (offset / path.path_length) * points
	
	with (path)
		return spline_get_point(t, path_table, path_closed, path_smooth, path_closed ? points : 0)
}
