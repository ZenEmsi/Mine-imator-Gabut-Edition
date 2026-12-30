function action_tl_frame_cam_fx_clrcor_invert(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_clrcor_invert, true)
	tl_value_set(e_value.CAM_FX_COLOR_INVERT, value, false)
	tl_value_set_done()
}
