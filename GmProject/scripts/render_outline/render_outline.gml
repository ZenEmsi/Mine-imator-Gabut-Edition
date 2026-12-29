/// @desc Draws outlines over a rendered image, with separate radii for silhouettes and inner edges.

function render_outline(surf)
{
	if (!render_camera_outline || render_pass)
		return surf
	
	var outer, inner, su;
	su = render_camera_effects[e_value.CAM_FX_OUTLINE_SU]
	if (su && (render_camera_effects[e_value.CAM_FX_OUTLINE_RADIUS] <= 0 || render_camera_effects[e_value.CAM_FX_OUTLINE_STRENGTH] <= 0))
		return surf
	if (su && renderer_current != e_renderer.QUICK)
		return render_outline_su(surf, render_surface_depth, render_surface_normal)
	
	outer = render_camera_effects[e_value.CAM_FX_OUTLINE_OUTER]
	inner = render_camera_effects[e_value.CAM_FX_OUTLINE_INNER]
	
	if (!su && outer <= 0 && inner <= 0)
		return surf
	
	// Radii are in pixels at 1080p, so exports match the viewport
	outer = min(32, outer * render_height / 1080)
	inner = min(32, inner * render_height / 1080)
	
	var prevmatrix, prevhash, prevforce;
	prevmatrix = aa_matrix
	prevhash = render_alpha_hash
	prevforce = render_alpha_hash_force
	aa_matrix = MAT_IDENTITY
	render_alpha_hash = false
	render_alpha_hash_force = true
	
	render_surface_outline_depth = surface_require(render_surface_outline_depth, render_width, render_height, true, surface_r32float)
	surface_set_target(render_surface_outline_depth)
	{
		draw_clear(c_white)
		gpu_set_blendmode_ext(bm_one, bm_zero)
		render_world_start(depth_far)
		render_world(e_render_mode.DEPTH)
		render_world_done()
		gpu_set_blendmode(bm_normal)
	}
	surface_reset_target()
	
	if (su)
	{
		aa_matrix = prevmatrix
		render_alpha_hash = prevhash
		render_alpha_hash_force = prevforce
		return render_outline_su(surf, render_surface_outline_depth, render_surface_outline_depth)
	}

	render_surface_outline_mask = surface_require(render_surface_outline_mask, render_width, render_height)
	render_surface_outline_dist = surface_require(render_surface_outline_dist, render_width, render_height)
	
	gpu_set_texrepeat(false)
	for (var pass = 0; pass < 3; pass++)
	{
		var source, target;
		source = (pass = 0 ? render_surface_outline_depth : (pass = 1 ? render_surface_outline_mask : render_surface_outline_dist))
		target = (pass = 0 ? render_surface_outline_mask : (pass = 1 ? render_surface_outline_dist : surf))
		
		surface_set_target(target)
		{
			if (pass < 2)
				gpu_set_blendmode_ext(bm_one, bm_zero)
			else
				gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha)
			
			render_shader_obj = shader_map[?shader_outline_lines]
			with (render_shader_obj)
			{
				shader_use()
				render_set_uniform_int(e_uniform.OUTLINE_PASS, pass)
				render_set_uniform_vec2(e_uniform.TEX_SIZE, render_width, render_height)
				render_set_uniform(e_uniform.NEAR, depth_near)
				render_set_uniform(e_uniform.FAR, depth_far)
				render_set_uniform(e_uniform.THRESHOLD, 0.25 / render_height)
				render_set_uniform(e_uniform.RADIUS, outer)
				render_set_uniform(e_uniform.POWER, inner)
				render_set_uniform_color(e_uniform.COLOR, render_camera_effects[e_value.CAM_FX_OUTLINE_COLOR], 1)
			}
			
			draw_surface_exists(source, 0, 0)
			
			with (render_shader_obj)
				shader_reset()
			
			gpu_set_blendmode(bm_normal)
		}
		surface_reset_target()
	}
	gpu_set_texrepeat(true)
	
	aa_matrix = prevmatrix
	render_alpha_hash = prevhash
	render_alpha_hash_force = prevforce
	
	return surf
}

function action_tl_frame_cam_fx_outline_outer(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_outer, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_OUTER, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_inner(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_inner, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_INNER, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_color(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_color, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_COLOR, value, false)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_su(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_su, false)
	tl_value_set(e_value.CAM_FX_OUTLINE_SU, value, false)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_radius(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_radius, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_RADIUS, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_strength(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_strength, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_STRENGTH, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_depth(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_depth, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_DEPTH, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_fade(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_fade, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_FADE, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_normals(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_normals, false)
	tl_value_set(e_value.CAM_FX_OUTLINE_NORMALS, value, false)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_threshold(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_threshold, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_THRESHOLD, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_falloff(value, add)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_falloff, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_FALLOFF, value, add)
	tl_value_set_done()
}

function action_tl_frame_cam_fx_outline_blend(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_blend, false)
	tl_value_set(e_value.CAM_FX_OUTLINE_BLEND, value, false)
	tl_value_set_done()
}

// Use 2.1's linear depth and packed normals. Quick mode only supplies depth.
function render_outline_su(surf, depthsurf, normalsurf)
{
	render_surface_outline_mask = surface_require(render_surface_outline_mask, render_width, render_height)
	surface_set_target(render_surface_outline_mask)
	{
		gpu_set_texrepeat(false)
		gpu_set_blendmode_ext(bm_one, bm_zero)
		render_shader_obj = shader_map[?shader_outline_lines]
		with (render_shader_obj)
		{
			shader_use()
			texture_set_stage(sampler_handle[e_sampler.DEPTH_BUFFER], surface_get_texture(depthsurf))
			texture_set_stage(sampler_handle[e_sampler.NORMAL_BUFFER], surface_get_texture(normalsurf))
			gpu_set_texrepeat_ext(sampler_handle[e_sampler.DEPTH_BUFFER], false)
			gpu_set_texrepeat_ext(sampler_handle[e_sampler.NORMAL_BUFFER], false)
			render_set_uniform_int(e_uniform.OUTLINE_PASS, depthsurf = normalsurf ? 4 : 3)
			render_set_uniform_vec2(e_uniform.TEX_SIZE, render_width, render_height)
			render_set_uniform(e_uniform.NEAR, depth_near)
			render_set_uniform(e_uniform.FAR, depth_far)
			render_set_uniform(e_uniform.RADIUS, render_camera_effects[e_value.CAM_FX_OUTLINE_RADIUS])
			render_set_uniform(e_uniform.POWER, 2 * render_camera_effects[e_value.CAM_FX_OUTLINE_STRENGTH])
			render_set_uniform(e_uniform.THRESHOLD, render_camera_effects[e_value.CAM_FX_OUTLINE_DEPTH] / 10000)
			render_set_uniform(e_uniform.SU_DEPTH_FADE, render_camera_effects[e_value.CAM_FX_OUTLINE_FADE] / 1000)
			render_set_uniform(e_uniform.SU_NORMAL, render_camera_effects[e_value.CAM_FX_OUTLINE_NORMALS] ? render_camera_effects[e_value.CAM_FX_OUTLINE_THRESHOLD] : -1)
			render_set_uniform(e_uniform.SU_NORMAL_FADE, render_camera_effects[e_value.CAM_FX_OUTLINE_FALLOFF])
			render_set_uniform_int(e_uniform.SU_BLEND, round(render_camera_effects[e_value.CAM_FX_OUTLINE_BLEND]))
			render_set_uniform_color(e_uniform.COLOR, render_camera_effects[e_value.CAM_FX_OUTLINE_SU_COLOR], 1)
		}
		draw_surface_exists(surf, 0, 0)
		with (render_shader_obj)
			shader_reset()
		gpu_set_blendmode(bm_normal)
		gpu_set_texrepeat(true)
	}
	surface_reset_target()
	return render_surface_outline_mask
}

function action_tl_frame_cam_fx_outline_su_color(value)
{
	tl_value_set_start(action_tl_frame_cam_fx_outline_su_color, true)
	tl_value_set(e_value.CAM_FX_OUTLINE_SU_COLOR, value, false)
	tl_value_set_done()
}
