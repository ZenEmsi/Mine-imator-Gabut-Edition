/// @desc Adds a file to the project. A file browser appears if no filename is given.
/// @arg [filename]

function asset_load(fn = "", iceowner = 0)
{
	if (history_undo)
	{
		with (history_data)
			history_destroy_loaded()
		
		tl_update_length()
		tl_update_list()
		lib_preview.update = true
		res_preview.update = true
		
		return false
	}
	else if (history_redo)
		fn = history_data.filename
	else
	{
		if (fn = "")
			fn = file_dialog_open_asset()
	}
	
	if (fn = "" || (!(history_redo && string_lower(filename_ext(fn)) = ".blend") && !file_exists_lib(fn)))
		return false
	
	var ext = string_lower(filename_ext(fn));
	var originalfile = fn;
	var isblend = (ext = ".blend");
	if (isblend)
	{
		fn = blender_import(fn, history_redo ? history_data.rig_snapshot : "", history_redo ? 0 : iceowner)
		if (fn = "")
			return false
		ext = ".miobject"
	}
	if (ext = ".zip")
	{
		// Query resource packs without extracting them first
		if (zip_is_resource_pack(fn))
		{
			action_res_pack_load(fn, false)
			return true
		}

		// Unzip and look for valid files
		var validfile = unzip_asset(fn);
		
		if (file_exists_lib(validfile))
		{
			fn = validfile
			ext = filename_ext(fn)
		} 
		else
		{
			// Look for pack
			if (directory_exists_lib(unzip_directory + "assets"))
				action_res_pack_load(fn)
			else
				error("error/open_asset_zip")
			return false
		}
	}
	
	// Check formats
	var legacy = false;
	switch (ext)
	{
		case ".miobject":
		case ".miparticles":
		case ".miproject":
			legacy = false
			break
		
		case ".object":
		case ".particles":
		case ".mproj":
		case ".mani":
			legacy = true
			break
		
		case ".miframes":
		case ".keyframes":
			log("Opening keyframes", fn)
			action_tl_keyframes_load(fn)
			return true
		
		case ".schematic":
		case ".schem":
		case ".nbt":
		case ".litematic":
		case ".blocks":
			log("Opening scenery", fn)
			action_lib_scenery_load(fn)
			return true
		
		case ".mimodel":
		case ".json":
			log("Opening model", fn)
			action_res_model_load(fn)
			return true
		
		case ".mp3":
		case ".wav":
		case ".ogg":
		case ".flac":
		case ".wma":
		case ".m4a":
			log("Opening audio", fn)
			action_res_sound_load(fn)
			return true
		
		case ".ttf":
			log("Adding font", fn)
			action_res_font_load(fn)
			return true
		
		case ".png":
		case ".jpg":
		case ".jpeg":
		case ".dat":
			log("Opening image", fn)
			ds_list_add(popup_import_image.filenames, fn)
			popup_import_image_show(popup_import_image.filenames[|0])
			return true
	}
	
	var hobj = null;
	if (!history_redo && !isblend)
		hobj = history_set(asset_load)
	
	// Post 1.1.0 (JSON)
	var rootmap;
	if (!legacy)
	{
		log("Opening asset", fn)
		rootmap = project_load_start(fn)
		if (isblend)
		{
			if (rootmap != null)
			{
				if (history_redo)
					hobj = history_data
				else
				{
					hobj = history_set(asset_load)
					hobj.rig_snapshot = blender_snapshot()
				}
			}
			if (rootmap = null)
				blender_cleanup()
		}
		if (rootmap = null)
			return false
	}
	
	// Pre 1.1.0 (buffer)
	else
	{
		log("Opening legacy asset", fn)
		if (!project_load_legacy_start(fn))
			return false
	}
	
	project_reset_loaded()
	project_update_counts()
	
	save_folder = project_folder
	load_folder = filename_dir(fn)
	log("save_folder", save_folder)
	log("load_folder", load_folder)
	
	switch (ext)
	{
		// Object
		case ".miproject":
		case ".miobject":
		{
			project_load_objects(rootmap)
			project_load_find_save_ids()
			project_load_update()
			break
		}
		case ".object":
		{
			project_load_legacy_objects()
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		// Particle spawner
		case ".miparticles":
		{
			var temp = new_obj(obj_template);
			with (temp)
			{
				loaded = true
				load_id = save_id
				save_id_map[?load_id] = load_id
				type = e_temp_type.PARTICLE_SPAWNER
				
				project_load_particles(rootmap[?"particles"])
				temp_add_lists()
			}
			
			project_load_objects(rootmap)
			project_load_find_save_ids()
			
			with (temp)
				with (temp_animate())
					loaded = true
			
			project_load_update()
			break
		}
		case ".particles":
		{
			var temp = new_obj(obj_template);
			with (temp)
			{
				loaded = true
				load_id = save_id
				save_id_map[?load_id] = load_id
				type = e_temp_type.PARTICLE_SPAWNER
				
				project_load_legacy_particles()
				temp_add_lists()
			}
			
			project_load_legacy_objects()
			project_load_find_save_ids()
			
			with (temp)
				with (temp_animate())
					loaded = true
			
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		// Legacy project
		case ".mproj":
		{
			with (new_obj(obj_data))
			{
				project_load_legacy_project()
				instance_destroy()
			}
			
			project_load_legacy_objects()
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
		
		case ".mani":
		{
			project_load_legacy_beta(false)
			project_load_find_save_ids()
			project_load_update()
			buffer_delete(buffer_current)
			break
		}
	}
	
	// Resources are copied from the staging directory by project_load_update
	if (isblend)
		blender_cleanup()

	// Mark for undo
	with (hobj)
	{
		filename = isblend ? originalfile : fn
		history_save_loaded()
	}
	
	project_reset_loaded()
	
	log("Asset loaded")
	
	return true
}
