/// @desc Adds the bundled Ice Cube rig model to the current project library.

function model_builtin_load_ice_cube()
{
	var source_folder, source_model, source_texture, target_model, target_texture;
	source_folder = data_directory + "Models/Ice Cube Rig/"
	source_model = source_folder + "Ice Cube Rig.mimodel"
	source_texture = source_folder + "ice_cube_default.png"
	target_model = project_folder + "/Ice Cube Rig.mimodel"
	target_texture = project_folder + "/ice_cube_default.png"
	
	if (!file_exists_lib(source_model) || !file_exists_lib(source_texture))
	{
		log("Could not find bundled Ice Cube rig")
		return null
	}
	
	if (!file_exists_lib(target_texture) && !file_copy_lib(source_texture, target_texture))
	{
		log("Could not copy Ice Cube rig texture")
		return null
	}
	
	if (!file_exists_lib(target_model) && !file_copy_lib(source_model, target_model))
	{
		log("Could not copy Ice Cube rig model")
		return null
	}
	
	var res = new_res(target_model, e_res_type.MODEL);
	if (res.replaced)
	{
		res_edit = res
		action_res_replace(target_model)
	}
	else
		with (res)
			res_load()
	
	return res
}
