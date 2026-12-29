/// @desc Draws outlines over a rendered image, with separate radii for silhouettes and inner edges.

function render_outline(surf)
{
	var outer, inner;
	outer = app.project_render_outline_outer
	inner = app.project_render_outline_inner
	
	if (!app.project_render_outline || render_pass || (outer <= 0 && inner <= 0))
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
				render_set_uniform_color(e_uniform.COLOR, app.project_render_outline_color, 1)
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

function action_project_render_outline(value)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_outline, project_render_outline, value, true)
	
	project_render_outline = value
}

function action_project_render_outline_outer(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_outline_outer, project_render_outline_outer, project_render_outline_outer * add + value, true)
	
	project_render_outline_outer = project_render_outline_outer * add + value
}

function action_project_render_outline_inner(value, add)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_outline_inner, project_render_outline_inner, project_render_outline_inner * add + value, true)
	
	project_render_outline_inner = project_render_outline_inner * add + value
}

function action_project_render_outline_color(value)
{
	if (!history_undo && !history_redo)
		history_set_var(action_project_render_outline_color, project_render_outline_color, value, true)
	
	project_render_outline_color = value
}
