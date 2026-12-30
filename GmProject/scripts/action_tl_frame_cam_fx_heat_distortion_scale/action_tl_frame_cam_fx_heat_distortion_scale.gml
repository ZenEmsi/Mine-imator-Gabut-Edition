function action_tl_frame_cam_fx_heat_distortion_scale(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_heat_distortion_scale, true)
	tl_value_set(e_value.CAM_FX_HEAT_DISTORTION_SCALE, value / 100, add)
	tl_value_set_done()
}
