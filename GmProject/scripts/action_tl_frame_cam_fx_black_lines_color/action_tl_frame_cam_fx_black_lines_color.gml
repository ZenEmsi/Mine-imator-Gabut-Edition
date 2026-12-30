function action_tl_frame_cam_fx_black_lines_color(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_black_lines_color, true)
	tl_value_set(e_value.CAM_FX_BLACK_LINES_COLOR, value, add)
	tl_value_set_done()
}
