function action_tl_frame_cam_fx_shutter(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_shutter, true)
	tl_value_set(e_value.CAM_FX_SHUTTER_SPEED, value, add)
	tl_value_set_done()
}
