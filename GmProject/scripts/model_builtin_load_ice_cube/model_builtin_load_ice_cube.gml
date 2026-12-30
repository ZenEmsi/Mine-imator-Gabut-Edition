/// @desc Installs the bundled original Ice Cube .blend and its runtime cache.

function model_builtin_load_ice_cube()
{
	var source_folder = data_directory + "Models/Ice Cube Rig/";
	var target_folder = project_folder + "/Ice Cube Rig";
	var files = ["ice_cube.blend", "ice_cube.blend.runtime.json", "ice_cube_default.png", "ice_cube_IceCubeReshade2023_png.png"];
	if (!directory_exists_lib(target_folder))
		directory_create_lib(target_folder)

	for (var i = 0; i < array_length(files); i++)
	{
		var source = source_folder + files[i];
		var target = target_folder + "/" + files[i];
		if (!file_exists_lib(source))
		{
			log("Missing bundled Ice Cube rig file", source)
			return null
		}
		if (!file_exists_lib(target) && !file_copy_lib(source, target))
		{
			log("Could not install bundled Ice Cube rig file", target)
			return null
		}
	}

	var res = new_res(target_folder + "/ice_cube.blend", e_res_type.MODEL);
	if (res.replaced)
	{
		res_edit = res
		action_res_replace(target_folder + "/ice_cube.blend")
	}
	else
		with (res)
			res_load()
	return res
}
