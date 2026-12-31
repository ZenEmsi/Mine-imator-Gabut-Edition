function action_tl_frame_rot_interpolation(mode)
{
	tl_value_set_start(action_tl_frame_rot_interpolation, true)
	tl_value_set(e_value.ROT_INTERPOLATION, mode, false)
	tl_value_set_done()
}
