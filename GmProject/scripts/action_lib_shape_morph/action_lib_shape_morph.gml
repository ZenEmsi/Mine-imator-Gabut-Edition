function action_lib_shape_morph(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_lib_shape_morph, temp_edit.shape_morph, temp_edit.shape_morph * add + value, true)
	
	with (temp_edit)
	{
		shape_morph = shape_morph * add + value
		temp_update_shape()
	}
	
	lib_preview.update = true
}
