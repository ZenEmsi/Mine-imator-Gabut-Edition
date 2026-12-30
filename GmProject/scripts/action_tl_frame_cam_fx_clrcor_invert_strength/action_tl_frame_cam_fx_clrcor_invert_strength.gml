function action_tl_frame_cam_fx_clrcor_invert_strength(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_clrcor_invert_strength, true)
	tl_value_set(e_value.CAM_FX_COLOR_INVERT_STRENGTH, value / 100, add)
	tl_value_set_done()
}
