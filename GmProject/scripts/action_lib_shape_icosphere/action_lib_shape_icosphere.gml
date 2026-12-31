function action_lib_shape_icosphere(enabled)
{
	if (!history_undo && !history_redo)
		history_set_var(action_lib_shape_icosphere, temp_edit.shape_icosphere, enabled, false)
	
	with (temp_edit)
	{
		shape_icosphere = enabled
		temp_update_shape()
	}
	
	lib_preview.update = true
}
