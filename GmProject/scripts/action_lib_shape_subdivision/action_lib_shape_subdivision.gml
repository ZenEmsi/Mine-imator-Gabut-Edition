function action_lib_shape_subdivision(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_lib_shape_subdivision, temp_edit.shape_subdivision, temp_edit.shape_subdivision * add + value, true)
	
	with (temp_edit)
	{
		shape_subdivision = shape_subdivision * add + value
		temp_update_shape()
	}
	
	lib_preview.update = true
}
