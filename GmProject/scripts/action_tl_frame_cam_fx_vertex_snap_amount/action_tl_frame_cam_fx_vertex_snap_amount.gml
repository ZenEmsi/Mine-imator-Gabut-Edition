function action_tl_frame_cam_fx_vertex_snap_amount(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_vertex_snap_amount, true)
	tl_value_set(e_value.CAM_FX_VERTEX_SNAP_AMOUNT, value, add)
	tl_value_set_done()
}
