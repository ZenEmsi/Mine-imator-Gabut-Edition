function action_tl_frame_cam_fx_black_lines_rotation(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_black_lines_rotation, true)
	tl_value_set(e_value.CAM_FX_BLACK_LINES_ROTATION, value, add)
	tl_value_set_done()
}
