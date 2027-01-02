/// @desc Renders the 3D model of the timeline instance.

function rig_collect_pose(rootid)
{
	for (var i = 0; i < ds_list_size(tree_list); i++)
		with (tree_list[|i])
			if (rig_mode_role = 4)
				blender_value(rootid, rig_index, value[e_value.POS_X])
			else if (rig_index >= 0)
			{
				blender_pose(rootid, rig_index, matrix, rig_solver)
				blender_stretch(rootid, rig_index, rig_stretch)
				rig_collect_pose(rootid)
			}
}

// Matrix of a track, for bones after the constraints of their rig
function rig_bone_matrix(track)
{
	var bonematrix = track.matrix;
	if (track.rig_index >= 0)
	{
		var roottrack = rig_root_for(track);
		if (roottrack != null)
			bonematrix = blender_bone(roottrack, track.rig_index, 0, bonematrix)
	}
	return bonematrix
}

// Move the handles of all bones to where the rig puts them. Returns whether
// other objects are attached to the bones and have to follow
function rig_follow_pose(rootid)
{
	var attached = false;
	for (var i = 0; i < ds_list_size(tree_list); i++)
	{
		var bone = tree_list[|i];
		if (bone.rig_index < 0)
		{
			if (rig_index >= 0)
			{
				bone.update_matrix = true
				attached = true
			}
		}
		else if (bone.rig_mode_role != 4)
			with (bone)
			{
				world_pos = matrix_position(blender_bone(rootid, rig_index, 0, matrix))
				matrix_parent_position = blender_bone(rootid, rig_index, 1, matrix_parent_position)
				matrix_parent_rotation = blender_bone(rootid, rig_index, 2, matrix_parent_rotation)
				matrix_rotation = matrix_multiply(matrix_create(vec3(0), transform_local_rot, vec3(1)), matrix_parent_rotation)
				if (rig_follow_pose(rootid))
					attached = true
			}
	}
	return attached
}

// Evaluate the rigs that changed once all their tracks are placed
function rig_update_poses(hastargets)
{
	var moved = false;
	with (obj_timeline)
		if (rig_index = -1 && blender_begin(id, rig_skin, rig_metadata))
		{
			blender_extrude(id, rig_extrude)
			rig_collect_pose(id)
			if (blender_evaluate(id, matrix) && (rig_follow_pose(id) || hastargets))
				moved = true
		}
	return moved
}

function rig_is_skin(asset)
{
	return asset != null && instance_exists(asset) && asset.object_index = obj_resource &&
		(asset.type = e_res_type.SKIN || asset.type = e_res_type.DOWNLOADED_SKIN)
}

function rig_material_image(asset)
{
	if (asset = null)
		return spr_shape
	var resource = res_eval(asset)
	var imageid = rig_is_skin(resource) ? resource.model_texture : resource.texture
	return imageid != null ? imageid : spr_shape
}

// The head above an Ice Cube is only there to work with. It goes away with the
// overlays of the view and never shows up in exports or shadows
function rig_guides_visible()
{
	if (render_active != null || render_view_current = null || !render_view_current.gizmos || !app.setting_overlay_view_shapes)
		return false
	return render_mode != e_render_mode.SELECT && render_mode != e_render_mode.PLACE_SELECT && render_mode != e_render_mode.PLACE_PARENT &&
		render_mode != e_render_mode.PREVIEW && render_mode != e_render_mode.HIGH_LIGHT_SUN_DEPTH &&
		render_mode != e_render_mode.HIGH_LIGHT_SPOT_DEPTH && render_mode != e_render_mode.HIGH_LIGHT_POINT_DEPTH
}

function rig_render_shape(textures)
{
	if (rig_index = -1)
	{
		if (render_mode != e_render_mode.CLICK && blender_begin(id, rig_skin, rig_metadata))
		{
			blender_extrude(id, rig_extrude)
			rig_collect_pose(id)
			matrix_set(matrix_world, matrix)
			if (is_array(rig_material_textures) && array_length(rig_material_textures) > 0)
			{
				var override_texture = textures[e_texture_channel.DIFFUSE]
				var guides = rig_guides_visible()
				for (var material = 0; material < array_length(rig_material_textures); material++)
				{
					var texture_object = save_id_find(rig_material_textures[material])
					var source_texture = rig_material_image(texture_object)
					source_texture = blender_eye_texture(id, material, source_texture, value, e_value.ICE_LEFT_IRIS)
					var material_buffer = blender_buffer(id, matrix, material)
					var guide_buffer = guides ? blender_buffer(id, matrix, -1 - material) : 0
					var skin_texture = override_texture != spr_shape && blender_skin_material(id, material) ? override_texture : source_texture
					if (material_buffer != 0)
					{
						var opacity = blender_opacity(id, material)
						if (opacity < 1 && render_mode != e_render_mode.CLICK)
							render_set_uniform_color(e_uniform.BLEND_COLOR, shader_blend_color, shader_blend_alpha * opacity)
						render_world_shape(temp.type, material_buffer, false, [ skin_texture, 0, 0 ])
						if (opacity < 1 && render_mode != e_render_mode.CLICK)
							render_set_uniform_color(e_uniform.BLEND_COLOR, shader_blend_color, shader_blend_alpha)
					}
					if (guide_buffer != 0)
						render_world_shape(temp.type, guide_buffer, false, [ skin_texture, 0, 0 ])
				}
			}
			else
				render_world_shape(temp.type, blender_buffer(id, matrix, 0), false, textures)
		}
	}
	else
	{
		if (rig_index >= 0)
		{
			var sizebone = max(0.01, rig_length / 16);
			matrix_set(matrix_world, matrix_multiply(matrix_create(vec3(0, rig_length / 2, 0), vec3(0), vec3(sizebone * 0.12, sizebone, sizebone * 0.12)), rig_bone_matrix(id)))
		}
		render_world_shape(temp.type, temp.shape_vbuffer, temp.shape_face_camera, textures)
	}
}

function render_world_tl()
{
	if (rig_index >= 0 && render_mode != e_render_mode.CLICK && render_mode != e_render_mode.SELECT && render_mode != e_render_mode.PLACE_SELECT && render_mode != e_render_mode.PLACE_PARENT)
		return 0

	// The narrow bone boxes are picking proxies only. Never outline them
    // when a parent is selected. Wired controls are picked in screen space.
    if (rig_index >= 0 && (render_mode != e_render_mode.CLICK || rig_control || array_length(rig_wire) > 0))
		return 0
	var volume_capture = (render_mode = e_render_mode.VOLUMETRIC_FOG_ENTRY || render_mode = e_render_mode.VOLUMETRIC_FOG_EXIT);
	var volumetricFogEnabled = (volumetric_fog_override != null ? volumetric_fog_override : value[e_value.FOG_VOLUME_ENABLED]);
	if (volume_capture)
	{
		if (!volumetricFogEnabled || id != render_volumetric_tl)
			return 0
	}
	else if (volumetricFogEnabled && render_mode != e_render_mode.CLICK && render_mode != e_render_mode.SELECT && render_mode != e_render_mode.PLACE_SELECT && render_mode != e_render_mode.PLACE_PARENT)
		return 0

	// Set raycast timeline
	if (type != e_tl_type.TEXT)
		world_raycast_set_tl(id)
	else
		world_raycast_set_tl(noone)

	// Transparent block pass
	if (render_world_blocks_transparent = true &&
		type != e_tl_type.STRUCTURE &&
		type != e_tl_type.SCENERY &&
		type != e_tl_type.BLOCK &&
		type != e_tl_type.MODEL &&
		type != e_tl_type.PARTICLE_SPAWNER)
		return 0
	
	// Only render glow effect?
	if ((glow && only_render_glow) && render_mode != e_render_mode.AUXILIARY && render_mode != e_render_mode.CLICK && !volume_capture)
		return 0
	
	// Not registered on shadow depth testing?
	if (!shadows && render_depth_pass && render_mode != e_render_mode.DEPTH)
		return 0
	
	// Click mode
	if (render_mode = e_render_mode.CLICK)
	{
		if (selected || lock || placed || parent_is_placed)
			return 0
		
		render_set_uniform_color(e_uniform.REPLACE_COLOR, id, 1)
	}
	
	// Scene test
	if (render_mode = e_render_mode.SCENE_TEST)
		render_set_uniform_color(e_uniform.REPLACE_COLOR, c_white, 1)
	
	// Outlined?
	else if (render_mode = e_render_mode.SELECT && !parent_is_selected && !selected)
		return 0
		
	else if (render_mode = e_render_mode.PLACE_SELECT && !parent_is_placed && !placed)
		return 0
		
	else if (render_mode = e_render_mode.PLACE_PARENT && !parent_is_place_target && !place_target)
		return 0
	
	// Box for clicking
	if (type = e_tl_type.PARTICLE_SPAWNER ||
		type = e_tl_type.CAMERA ||
		type_is_light(type))
	{
		if (render_mode = e_render_mode.CLICK && render_world_blocks_transparent != true)
		{
			render_set_texture(null, spr_shape)
			if (type = e_tl_type.AREA_LIGHT)
			{
				var areasizex = max(0, value[e_value.LIGHT_AREA_SIZE_X]);
				var areasizez = max(0, value[e_value.LIGHT_AREA_SIZE_Z]);
				if (areasizex <= view_3d_control_size && areasizez <= view_3d_control_size)
					vbuffer_render(render_click_box, world_pos)
				else
				{
					var oldmat = matrix_get(matrix_world);
					var areamat = matrix_copy(matrix);
					matrix_remove_scale(areamat)
					var clicksize = vec3(max(areasizex, view_3d_control_size), view_3d_control_size, max(areasizez, view_3d_control_size));
					clicksize = vec3_div(clicksize, view_3d_box_size)
					matrix_set(matrix_world, matrix_multiply(matrix_create(vec3(0), vec3(0), clicksize), areamat))
					vertex_submit(render_click_box, pr_trianglelist, -1)
					matrix_set(matrix_world, oldmat)
				}
			}
			else
				vbuffer_render(render_click_box, world_pos)
		}
		
		if (type != e_tl_type.PARTICLE_SPAWNER) // Only proceed with rendering for particles
			return 0
	}
	
	// Discard alpha zero objects
	if ((value_inherit[e_value.ALPHA] * 1000) = 0)
		return 0
	
	// Set render options
	if (render_res_diffuse != null && render_res_diffuse.object_index = obj_resource)
		render_apply_res(render_res_diffuse)
	
	// Model parts without shapes draw nothing, skip their uniforms
	if (type = e_tl_type.MODEL_PART && (model_part = null || render_res_diffuse = null || model_part.shape_list = null))
		return 0
	
	render_set_culling(volume_capture ? true : !backfaces, volume_capture && render_mode = e_render_mode.VOLUMETRIC_FOG_EXIT)
	
	shader_blend_color = render_fast_pass ? c_white : value_inherit[e_value.RGB_MUL]
	shader_blend_alpha = value_inherit[e_value.ALPHA]
	
	if (render_mode != e_render_mode.CLICK)
		render_set_uniform_color(e_uniform.BLEND_COLOR, shader_blend_color, shader_blend_alpha)
	
	if (!render_depth_pass)
	{
		shader_texture_filter_linear = texture_blur
		shader_texture_filter_mipmap = (app.project_render_texture_filtering && texture_filtering)
	}
	
	// Fast pass
	if (render_fast_pass)
		return render_world_tl_fast()
	
	if (render_mode = e_render_mode.G_BUFFERS || (render_mode = e_render_mode.COLOR && render_color_combined))
		render_set_uniform(e_uniform.SSAO, ssao ? shader_blend_alpha : 0)
	
	if (colors_ext != shader_uniform_color_ext ||
		value_inherit[e_value.RGB_ADD] != shader_uniform_rgb_add ||
		value_inherit[e_value.HSB_ADD] != shader_uniform_hsb_add ||
		value_inherit[e_value.RGB_SUB] != shader_uniform_rgb_sub ||
		value_inherit[e_value.HSB_SUB] != shader_uniform_hsb_sub ||
		value_inherit[e_value.HSB_MUL] != shader_uniform_hsb_mul ||
		value_inherit[e_value.MIX_COLOR] != shader_uniform_mix_color ||
		value_inherit[e_value.MIX_PERCENT] != shader_uniform_mix_percent)
	{
		shader_uniform_color_ext = colors_ext
		shader_uniform_rgb_add = value_inherit[e_value.RGB_ADD]
		shader_uniform_hsb_add = value_inherit[e_value.HSB_ADD]
		shader_uniform_rgb_sub = value_inherit[e_value.RGB_SUB]
		shader_uniform_hsb_sub = value_inherit[e_value.HSB_SUB]
		shader_uniform_hsb_mul = value_inherit[e_value.HSB_MUL]
		shader_uniform_mix_color = value_inherit[e_value.MIX_COLOR]
		shader_uniform_mix_percent = value_inherit[e_value.MIX_PERCENT]
		
		render_set_uniform_int(e_uniform.COLORS_EXT, shader_uniform_color_ext)
		render_set_uniform_color(e_uniform.RGB_ADD, shader_uniform_rgb_add, 1)
		render_set_uniform_color(e_uniform.HSB_ADD, shader_uniform_hsb_add, 1)
		render_set_uniform_color(e_uniform.RGB_SUB, shader_uniform_rgb_sub, 1)
		render_set_uniform_color(e_uniform.HSB_SUB, shader_uniform_hsb_sub, 1)
		render_set_uniform_color(e_uniform.HSB_MUL, shader_uniform_hsb_mul, 1)
		render_set_uniform_color(e_uniform.MIX_COLOR, shader_uniform_mix_color, shader_uniform_mix_percent)
	}
	
	if (!render_alpha_hash_force)
	{
		render_alpha_hash = render_alpha_hash_allowed && (alpha_mode = e_alpha_mode.DEFAULT ? app.project_render_alpha_mode : alpha_mode)
		render_set_uniform_int(e_uniform.ALPHA_HASH, render_alpha_hash)
	}
	
	if (value_inherit[e_value.EMISSIVE] != shader_uniform_emissive)
	{
		shader_uniform_emissive = value_inherit[e_value.EMISSIVE]
		render_set_uniform(e_uniform.EMISSIVE, shader_uniform_emissive)
	}

	if (value_inherit[e_value.METALLIC] != shader_uniform_metallic)
	{
		shader_uniform_metallic = value_inherit[e_value.METALLIC]
		render_set_uniform(e_uniform.METALLIC, shader_uniform_metallic)
	}

	if (value_inherit[e_value.ROUGHNESS] != shader_uniform_roughness)
	{
		shader_uniform_roughness = value_inherit[e_value.ROUGHNESS]
		render_set_uniform(e_uniform.ROUGHNESS, shader_uniform_roughness)
	}

	if (value_inherit[e_value.NORMAL_STRENGTH] != shader_uniform_normal_strength)
	{
		shader_uniform_normal_strength = value_inherit[e_value.NORMAL_STRENGTH]
		render_set_uniform(e_uniform.NORMAL_STRENGTH, shader_uniform_normal_strength)
	}
	
	if (wind != shader_uniform_wind)
	{
		shader_uniform_wind = wind
		render_set_uniform(e_uniform.WIND_ENABLE, shader_uniform_wind)
	}
	
	if (wind_terrain != shader_uniform_wind_terrain)
	{
		shader_uniform_wind_terrain = wind_terrain
		render_set_uniform(e_uniform.WIND_TERRAIN, shader_uniform_wind_terrain)
	}
	
	var renderfog = (app.env_fog_show && fog);
	if (renderfog != shader_uniform_fog)
	{
		shader_uniform_fog = renderfog
		render_set_uniform_int(e_uniform.FOG_SHOW, shader_uniform_fog)
	}
	
	if (value_inherit[e_value.SUBSURFACE] != shader_uniform_sss ||
		value_inherit[e_value.SUBSURFACE_RADIUS_RED] != shader_uniform_sss_red ||
		value_inherit[e_value.SUBSURFACE_RADIUS_GREEN] != shader_uniform_sss_green ||
		value_inherit[e_value.SUBSURFACE_RADIUS_BLUE] != shader_uniform_sss_blue ||
		value_inherit[e_value.SUBSURFACE_COLOR] != shader_uniform_sss_color)
	{
		shader_uniform_sss = value_inherit[e_value.SUBSURFACE]
		shader_uniform_sss_red = value_inherit[e_value.SUBSURFACE_RADIUS_RED]
		shader_uniform_sss_green = value_inherit[e_value.SUBSURFACE_RADIUS_GREEN]
		shader_uniform_sss_blue = value_inherit[e_value.SUBSURFACE_RADIUS_BLUE]
		shader_uniform_sss_color = value_inherit[e_value.SUBSURFACE_COLOR]
		
		render_set_uniform(e_uniform.SSS, shader_uniform_sss)
		render_set_uniform_vec3(e_uniform.SSS_RADIUS, shader_uniform_sss_red, shader_uniform_sss_green, shader_uniform_sss_blue)
		render_set_uniform_color(e_uniform.SSS_COLOR, shader_uniform_sss_color, 1.0)
	}
	
	var windstrength = app.env_wind_strength * app.setting_wind_enable * value_inherit[e_value.WIND_INFLUENCE];
	if (windstrength != shader_uniform_wind_strength ||
		windstrength * app.env_wind_directional_strength != shader_uniform_wind_directional_strength)
	{
		shader_uniform_wind_strength = windstrength
		shader_uniform_wind_directional_strength = windstrength * app.env_wind_directional_strength
		render_set_uniform(e_uniform.WIND_STRENGTH, shader_uniform_wind_strength)
		render_set_uniform(e_uniform.WIND_DIRECTIONAL_STRENGTH, shader_uniform_wind_directional_strength)
	}
	
	var prevblend = null;
	
	// Object blend mode
	if (blend_mode != "normal" && (render_mode = e_render_mode.COLOR || render_mode = e_render_mode.COLOR_FOG || render_mode = e_render_mode.COLOR_FOG_LIGHTS || render_mode = e_render_mode.ALPHA_FIX))
	{
		if (render_mode = e_render_mode.ALPHA_FIX)
			return 0
		
		prevblend = gpu_get_blendmode()
		
		var blend = blend_mode_map[? blend_mode];
		if (is_array(blend))
			gpu_set_blendmode_ext(blend[0], blend[1])
		else
			gpu_set_blendmode(blend)
	}
	
	// Glow
	var glowonlycombined = glow && only_render_glow && render_mode = e_render_mode.AUXILIARY;
	render_set_uniform_int(e_uniform.ONLY_RENDER_GLOW, glowonlycombined)

	if (glow != shader_uniform_glow ||
		glow_texture != shader_uniform_glow_texture ||
		value_inherit[e_value.GLOW_COLOR] != shader_uniform_glow_color)
	{
		shader_uniform_glow = glow
		shader_uniform_glow_texture = glow_texture
		shader_uniform_glow_color = value_inherit[e_value.GLOW_COLOR]
		
		if (shader_uniform_glow)
		{
			render_set_uniform_int(e_uniform.GLOW, 1)
			render_set_uniform_int(e_uniform.GLOW_TEXTURE, glow_texture)
			render_set_uniform_color(e_uniform.GLOW_COLOR, shader_uniform_glow_color, 1)
		}
		else
		{
			render_set_uniform_int(e_uniform.GLOW, 0)
			render_set_uniform_int(e_uniform.GLOW_TEXTURE, 0)
			render_set_uniform_color(e_uniform.GLOW_COLOR, c_black, 0)
		}
	}

	if (glow && only_render_glow && !volume_capture)
	{
		prevblend = gpu_get_blendmode()
		gpu_set_blendmode(bm_add)
	}

	if (glowonlycombined)
		gpu_set_zwriteenable(false)
	
	// Glint mode
	if (render_shader_obj.uniform_handle[e_uniform.GLINT_ENABLED] > -1 && (render_mode != e_render_mode.G_BUFFERS || render_glint))
	{
		render_set_uniform_int(e_uniform.GLINT_ENABLED, glint_enabled ? 1 : 0)
		
		if (glint_enabled)
		{
			var glintres, tex, spd;
			glintres = res_eval(glint_tex)
			if (glintres.texture)
				tex = glintres.texture
			else
				tex = (glint_mode = e_glint.ITEM ? glintres.glint_item_texture : glintres.glint_armor_texture)
			
			texture_set_stage(render_shader_obj.sampler_handle[e_sampler.GLINT_TEXTURE], sprite_get_texture(tex, 0))
			
			spd = app.env_time * glint_speed * app.project_render_glint_speed
			render_set_uniform_vec2(e_uniform.GLINT_OFFSET, spd * (0.000625), spd * (0.00125))
			render_set_uniform(e_uniform.GLINT_STRENGTH, app.project_render_glint_strength * glint_strength)
			render_set_uniform_vec2(e_uniform.GLINT_SIZE, sprite_get_width(tex) * 2 * glint_scale, sprite_get_height(tex) * 2 * glint_scale)
		}
	}
	
	// Render
	if (type != e_tl_type.PARTICLE_SPAWNER)
	{
		matrix_set(matrix_world, matrix_render)
		
		// Reset material textures for other timelines
		if (!type_is_structure(type) && type != e_tl_type.BLOCK && type != e_tl_type.MODEL_PART)
		{
			render_set_material_textures_none()
			render_set_uniform_int(e_uniform.MATERIAL_FORMAT, e_material.FORMAT_NONE)
		}
		
		render_set_uniform_vec2(e_uniform.TEXTURE_OFFSET, 0, 0)
		
		switch (type)
		{
			case e_tl_type.MODEL_PART:
			{
				if (model_part = null || render_res_diffuse = null)
					break
				
				render_world_model_part(model_part, render_res_diffuse, temp.model_texture_name_map, model_shape_vbuffer_map, temp.model_color_map, temp.model_shape_hide_list, temp.model_shape_texture_name_map, true)
				break
			}
			
			case e_tl_type.STRUCTURE:
			case e_tl_type.SCENERY:
			{
				render_world_scenery(null, render_res_diffuse, render_res_normal, render_res_material)
				break
			}

			case e_tl_type.BLOCK:
			{
				render_world_block_meshes(temp, render_res_diffuse, render_res_normal, render_res_material)
				break
			}
			
			case e_tl_type.ITEM:
			{
				var itemanimate = (parent = null || parent = app || parent.object_index != obj_timeline || parent.type != e_tl_type.MODEL_PART);
				if (item_vbuffer = null)
					render_world_item(temp.item_vbuffer, item_res, item_normal_res, item_material_res, temp.item_sheet, temp.item_3d, temp.item_face_camera, temp.item_bounce && itemanimate, temp.item_spin && itemanimate)
				else
					render_world_item(item_vbuffer, item_res, item_normal_res, item_material_res, item_sheet, temp.item_3d, temp.item_face_camera, temp.item_bounce && itemanimate, temp.item_spin && itemanimate)
				
				break
			}
			
			case e_tl_type.TEXT:
			{
				var outline = null;
				if (has_temp && !value[e_value.TEXT_CUSTOM_OUTLINE])
				{
					if (temp.text_outline)
						outline = temp.text_outline_color
				}
				else if (value[e_value.TEXT_OUTLINE])
					outline = value[e_value.TEXT_OUTLINE_COLOR]
				
				render_world_text(text_vbuffer, text_texture, temp.text_face_camera, text_res, outline)
				
				break
			}
			
			case e_tl_type.MODEL:
			{
				if (temp.model != null)
				{
					var res = res_eval(value_inherit[e_value.TEXTURE_OBJ]);
					if (res = null)
						res = res_eval(temp.model_tex)
					
					if (res = null || res.block_sheet_texture[e_block_sheet.STATIC16] = null)
						res = mc_res
					
					render_world_block_meshes(temp.model, res, project_pack_res, project_pack_res)
					
					with (temp)
						res = temp_get_model_texobj(other.value_inherit[e_value.TEXTURE_OBJ])
					
					if (render_world_blocks_transparent != true)
						render_world_block_map(temp.model.model_block_map, res)
				}
				
				break
			}
			
			case e_tl_type.PATH:
			{
				if (path_vbuffer != null)
				{
					var texobj, matobj, normobj, tex, texmat, texnorm;
					texobj = tl_path_get_texobj(value_inherit[e_value.TEXTURE_OBJ])
					matobj = tl_path_get_texobj(value_inherit[e_value.TEXTURE_MATERIAL_OBJ])
					normobj = tl_path_get_texobj(value_inherit[e_value.TEXTURE_NORMAL_OBJ])
					
					if (texobj = null)
						tex = spr_shape
					else
						tex = texobj.texture
					
					if (matobj = null)
					{
						texmat = 0
						render_set_uniform_int(e_uniform.MATERIAL_FORMAT, e_material.FORMAT_NONE)
					}
					else
					{
						texmat = matobj.texture
						render_set_uniform_int(e_uniform.MATERIAL_FORMAT, matobj.material_format)
					}
					
					if (normobj = null)
						texnorm = 0
					else
						texnorm = normobj.texture
					
					render_set_texture(texobj, tex)
					render_set_texture(matobj, texmat, e_texture_channel.MATERIAL)
					render_set_texture(normobj, texnorm, e_texture_channel.NORMAL)
					
					vbuffer_render(path_vbuffer)
				}
				break
			}
			
			default: // Shapes
			{
				var tex, matres, normres, texmat, normtex;
				with (temp)
				{
					var diffuseasset = other.value_inherit[e_value.TEXTURE_OBJ]
					if (other.rig_index = -1 && diffuseasset != 0 && rig_is_skin(diffuseasset))
						tex = rig_material_image(diffuseasset)
					else
						tex = temp_get_shape_tex(temp_get_shape_texobj(diffuseasset))
					
					matres = temp_get_shape_tex_material_obj(other.value_inherit[e_value.TEXTURE_MATERIAL_OBJ])
					texmat = matres != null ? temp_get_shape_tex(matres) : 0
					normres = temp_get_shape_tex_normal_obj(other.value_inherit[e_value.TEXTURE_NORMAL_OBJ])
					normtex = normres != null ? temp_get_shape_tex(normres) : 0
					
					if (matres != null)
						render_set_uniform_int(e_uniform.MATERIAL_FORMAT, matres.material_format)
					else
						render_set_uniform_int(e_uniform.MATERIAL_FORMAT, e_material.FORMAT_NONE)
				}
				
				if (type = e_tl_type.SURFACE && video_texture != null)
					tex = video_texture
				rig_render_shape([ tex, texmat, normtex ])
				
				break
			}
		}
	} 
	else if (render_particles) 
	{
		for (var p = 0; p < ds_list_size(particle_list); p++)
			with (particle_list[|p])
				render_world_particle()
	}
	
	// Reset
	matrix_world_reset()
	shader_texture_surface = false
	
	if (prevblend != null)
	{
		if (prevblend = bm_normal && (render_mode = e_render_mode.COLOR || render_mode = e_render_mode.COLOR_FOG || render_mode = e_render_mode.COLOR_FOG_LIGHTS || render_mode = e_render_mode.AUXILIARY))
			gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha)
		else
			gpu_set_blendmode(prevblend)
	}

	if (glowonlycombined)
		gpu_set_zwriteenable(true)
}
