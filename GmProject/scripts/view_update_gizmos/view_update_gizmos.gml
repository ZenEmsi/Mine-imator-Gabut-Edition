/// @arg view
/// @arg camera

// Draw and hit-test exactly the same projected Blender control lines. Picking
// stays generous enough for thin Blender pole controls at normal zoom
function rig_wire_lines(track, roottrack, picking, mx, my)
{
	return blender_wire(roottrack, track.rig_index, track.rig_wire, track.matrix, view_proj_matrix, app.content_width, app.content_height, picking, mx, my)
}

// Whether a control of a rig is left out, either as a detail or because it
// does nothing right now
function rig_wire_hidden(track, roottrack)
{
	if (track.selected)
		return false
	if (track.rig_tool >= 3 && track.rig_mode_role != 2 && !roottrack.rig_details)
		return true
	return !blender_shown(roottrack, track.rig_index)
}

function view_update_gizmos(view, cam)
{
	var prevcolor, prevalpha, prevmouseon;
	prevcolor = draw_get_color()
	prevalpha = draw_get_alpha()
	prevmouseon = content_mouseon
	
	if (view.overlay_mouseon)
		content_mouseon = false
	
	view.update_gizmos = false
	view.surface_control_edit = view_control_edit
	view.control_mouseon = null
	view_control_show_all = (transform_space != e_transform_space.GIMBAL && window_busy = "render/control" &&
		view_control_edit_view = view && view_control_edit >= e_view_control.ROT_X && view_control_edit <= e_view_control.ROT_Z)
	
	// Re-use this view's camera without rendering the scene
	render_view_current = view
	render_camera = cam
	render_width = content_width
	render_height = content_height
	render_ratio = content_width / content_height
	cam_from = point3D_copy(view.surface_cam_from)
	cam_to = point3D_copy(view.surface_cam_to)
	cam_up = point3D_copy(view.surface_cam_up)
	cam_fov = view.surface_cam_fov
	cam_near = view.surface_cam_near
	cam_far = view.surface_cam_far
	cam_far_prev = cam_far
	proj_matrix = array_copy_1d(view.surface_proj_matrix)
	view_matrix = array_copy_1d(view.surface_view_matrix)
	view_proj_matrix = array_copy_1d(view.surface_view_proj_matrix)
	
	view.surface_gizmos = surface_require(view.surface_gizmos, content_width, content_height, false)
	view.surface_gizmos_temp = surface_require(view.surface_gizmos_temp, content_width, content_height, false)
	
	render_set_projection_ortho(0, 0, content_width, content_height, 0)
	matrix_set(matrix_world, MAT_IDENTITY)
	gpu_set_ztestenable(false)
	
	draw_set_color(c_white)
	draw_set_alpha(1)
	
	surface_set_target(view.surface_gizmos_temp)
	{
		draw_clear_alpha(c_black, 0)
		gpu_set_blendmode_ext_sepalpha(bm_src_alpha, bm_inv_src_alpha, bm_one, bm_inv_src_alpha)
		
		if (view.gizmos && !place_build)
		{
			// Shapes
			if (setting_overlay_view_shapes)
			{
				with (obj_timeline)
				{
					// Most tracks of a rig never draw anything
					if (rig_index >= 0 && (rig_helper || rig_mode_role = 4 || (rig_control && !selected && rig_mode_role != 1)))
						continue
					with (app)
					{
						var tl = other.id;
						var rigroot = null;
						if (tl.rig_index >= 0)
							rigroot = rig_root_for(tl)
						// While dragging one rig control, clear its sibling controls so
						// the posed character remains visible. Restore them on mouse-up.
						if (window_busy = "render/control" && tl.rig_index >= 0 &&
							tl != tl_edit && rigroot = rig_root_for(tl_edit))
							continue
						if (tl.hide || tl.rig_mode_hidden || tl.rig_mode_gizmo_hidden || !tl.value_inherit[e_value.VISIBLE])
							continue
					
						if ((tl.selected || tl.parent_is_selected) && place_selection)
							draw_set_color(c_yellow)
						else
							draw_set_color((tl.selected || tl.parent_is_selected) ? c_white : c_controls)
					
						if (rigroot != null && rig_wire_hidden(tl, rigroot))
                            continue
                        // Draw a relationship guide from the pole controller to
                        // its IK target so the pole is easy to identify in a pose.
                        if (tl.rig_mode_role = 1 && string_pos(" IK Pole", tl.name) > 0 && tl.rig_mode_target != "")
                        {
                            var ownertrack = rigroot;
                            var targettrack = save_id_find(tl.rig_mode_target);
                            if (ownertrack != null && targettrack != null && targettrack != noone)
                            {
                                var pole_matrix = blender_control_matrix(ownertrack, tl.rig_index, tl.matrix);
                                var target_matrix = blender_control_matrix(ownertrack, targettrack.rig_index, targettrack.matrix);
                                var pole_screen = view_shape_project(point3D_mul_matrix(point3D(0), pole_matrix));
                                var pole_error = point3D_project_error;
                                var target_screen = view_shape_project(point3D_mul_matrix(point3D(0), target_matrix));
                                var target_error = point3D_project_error;
                                if (!pole_error && !target_error)
                                {
                                    draw_set_color(tl.selected ? c_yellow : tl.rig_color)
                                    draw_set_alpha(0.55)
                                    view_shape_line_draw(pole_screen, target_screen)
                                    draw_set_alpha(1)
                                }
                            }
                        }
                        if (tl.rig_index >= 0 && (!tl.rig_control || tl.selected))
						{
							if (tl.selected)
								draw_set_color(c_yellow)
							if (array_length(tl.rig_wire) > 0 && rigroot != null)
							{
								draw_set_color(tl.selected ? c_yellow : tl.rig_color)
								rig_wire_lines(tl, rigroot, false, 0, 0)
							}
							else
								view_shape_bone(point3D(0), tl.rig_length, rig_bone_matrix(tl), true)
						}
						else if ((tl.type = e_tl_type.AUDIO_TRACK && tl.audio_spatial) ||
							(tl.type = e_tl_type.SURFACE && tl.video_texture != null && tl.video_spatial))
						{
							view_shape_circle(tl.world_pos, 2)
							view_shape_circle(tl.world_pos, tl.audio_radius)
						}
						else if (tl.type = e_tl_type.SPOT_LIGHT)
							view_shape_spotlight(tl)
						else if (tl.type = e_tl_type.POINT_LIGHT)
							view_shape_pointlight(tl)
						else if (tl.type = e_tl_type.AREA_LIGHT)
						{
							var width = max(0, tl.value[e_value.LIGHT_AREA_SIZE_X]) * 0.5;
							var depth_c = max(0, tl.value[e_value.LIGHT_AREA_SIZE_Z]) * 0.5;
							view_shape_draw([
								point3D(-width, -0.05, -depth_c), point3D(-width, -0.05, depth_c), point3D(width, -0.05, -depth_c), point3D(width, -0.05, depth_c),
								point3D(-width, 0.05, -depth_c), point3D(-width, 0.05, depth_c), point3D(width, 0.05, -depth_c), point3D(width, 0.05, depth_c)
							], tl.matrix)
						}
						else if (tl.type = e_tl_type.CAMERA && tl != cam)
							view_shape_camera(tl)
						else if (tl.type = e_tl_type.PARTICLE_SPAWNER)
							view_shape_particles(tl)
						else if (tl.type = e_tl_type.PATH)
							view_shape_path(view, tl)
					
						if (debug_show_bones && tl.selected && tl.type = e_tl_type.MODEL_PART && array_length(tl.part_joints_pos) > 0)
						{
							// Draw bones
							for (var i = 0; i < 2; i++)
								view_shape_bone(tl.part_joints_pos[i], point3D_distance(tl.part_joints_pos[i], tl.part_joints_pos[i + 1]), tl.part_joints_bone_matrix[i])
						}
					}
				}
			}
			
			// Controls
			if (setting_overlay_view_controls && tl_edit != null && tl_edit != cam && tl_edit.rig_mode_role != 4 && !place_selection)
			{
				var vis;
				with (tl_edit)
					vis = (value_inherit[e_value.VISIBLE] && !hide)
				
				// Update 2D position
				tl_edit.world_pos_2d = view_shape_project(tl_edit.world_pos)
				tl_edit.world_pos_2d_error = (point3D_project_error || tl_edit.world_pos_2d[X] < 0 || tl_edit.world_pos_2d[Y] < 0 || tl_edit.world_pos_2d[X] >= content_width || tl_edit.world_pos_2d[Y] >= content_height)
				
				if (vis || view_control_edit)
				{
					view_control_ratio = 1//max(1, (100 / content_height) * 1.25)
					
					// Hide the other controls while freely rotating
					if (window_busy != "render/control" || (view_control_edit != e_view_control.ROT_FREE && view_control_edit != e_view_control.ROT_VIEW && view_control_edit != e_view_control.ROT_ANGLE_FREE))
					{
						if (tl_edit.value_type[e_value_type.TRANSFORM_SCA] && (setting_tool_scale || setting_tool_transform))
							view_control_scale(view)

						if (tl_edit.value_type[e_value_type.CAMERA] && tl_edit.value[e_value.CAM_ROTATE])
							view_control_camera(view)

						if (!(tl_edit.rig_flags & 1) && tl_edit.value_type[e_value_type.TRANSFORM_POS] && (setting_tool_move || setting_tool_transform))
							view_control_move(view)

						if (tl_edit.value_type[e_value_type.TRANSFORM_ROT] && (setting_tool_rotate || setting_tool_transform))
							view_control_rotate(view)

						if (tl_edit.value_type[e_value_type.TRANSFORM_BEND] && setting_tool_bend)
							view_control_bend(view)

						if (tl_edit.value_type[e_value_type.TRANSFORM_BEND] && (setting_tool_rotate || setting_tool_bend || setting_tool_transform))
							view_control_bend_move(view)
					}
					
					// Give every other handle priority over the rotation sphere
					if (tl_edit.value_type[e_value_type.CAMERA] && tl_edit.value[e_value.CAM_ROTATE])
						view_control_rotate_free(view, true)

					if (tl_edit.value_type[e_value_type.TRANSFORM_ROT] && (setting_tool_rotate || setting_tool_transform))
						view_control_rotate_free(view)
					
					if (window_busy = "render/control" && view_control_edit_view = view)
						app_mouse_wrap(content_x, content_y, content_width, content_height)
					
					if (view_control_edit = e_view_control.ROT_ANGLE_FREE)
					{
						var pos = view_shape_project(tl_edit.world_pos_rotate);
						if (!point3D_project_error)
							draw_circle_ext(pos[X] + 1, pos[Y] + 1, 6, false, 64, c_white, 1)
					}
					else if (!tl_edit.world_pos_2d_error && (tl_edit.value_type[e_value_type.TRANSFORM_POS] || view_control_edit = e_view_control.ROT_FREE || view_control_edit = e_view_control.ROT_VIEW))
						draw_circle_ext(tl_edit.world_pos_2d[X] + 1, tl_edit.world_pos_2d[Y] + 1, 6, false, 64, c_white, 1)
				}
			}
			
			// Start a screen-plane drag from a Blender handle, preserving the
            // initial pointer offset and using the normal keyframe/undo path.
            if (content_mouseon && mouse_left_pressed && window_busy = "" &&
                view.control_mouseon_last = null && setting_overlay_view_shapes &&
                setting_overlay_view_controls && place_tl = null && !place_selection &&
                !keyboard_check(vk_shift) && !keyboard_check(vk_control) &&
                !setting_tool_scale && !setting_tool_select && !setting_separate_tool_modes)
            {
                var nearest = null, distancewire = 12;
                var pxwire = mouse_x - content_x, pywire = mouse_y - content_y;
                with (obj_timeline)
                {
                    if (rig_tool <= 0 || rig_index < 0 || (rig_flags & 1) || hide || lock || !value_inherit[e_value.VISIBLE])
                        continue
                    var wireroot = rig_root_for(id);
                    if (wireroot = null || rig_wire_hidden(id, wireroot))
                        continue
                    var hitwire = rig_wire_lines(id, wireroot, true, pxwire, pywire);
                    if (hitwire < distancewire)
                    {
                        distancewire = hitwire
                        nearest = id
                    }
                }
                if (nearest != null && (nearest.rig_tool = 1 || nearest.rig_tool = 3))
                {
                    action_tl_select_single(nearest)
                    if (tl_edit = nearest && (setting_tool_move || setting_tool_transform))
                    {
                        action_tl_play_break()
                        window_focus = string(view)
                        window_busy = "render/control"
                        view_control_edit = e_view_control.POS_PAN
                        view_control_edit_view = view
                        with (tl_edit)
                            app.view_control_value = tl_value_get_vec3(e_value.POS_X)
                        view_control_matrix = null
                        view_control_plane_start(tl_edit.world_pos, point3D_sub(cam_from, tl_edit.world_pos))
                    }
                }
            }

            // Guides
			if (setting_overlay_view_guides)
			{
				with (obj_timeline)
				{
					with (app)
					{
						var tl = other.id;
						
						if (tl.hide || !tl.value_inherit[e_value.VISIBLE])
							continue
						
						if (tl.type = e_tl_type.SPOT_LIGHT && tl_edit = tl)
							view_shape_spotlight_guide(tl)
						else if (tl.type = e_tl_type.POINT_LIGHT && tl_edit = tl)
							view_shape_pointlight_guide(tl)
						
						else if (tl.type = e_tl_type.CAMERA)
						{
							// Use selected camera OR active camera
							if ((tl_edit = tl && tl != cam) || ((tl_edit = null || tl_edit.type != e_tl_type.CAMERA) && tl = timeline_camera))
								view_shape_camera_frustum(tl)
						}
					}
				}
			}
		}
	}
	
	surface_reset_target()
	
	// Anti-alias the premultiplied gizmo overlay before caching it
	gpu_set_texrepeat(false)
	gpu_set_texfilter(true)
	gpu_set_blendmode_ext(bm_one, bm_zero)
	draw_set_alpha(1)
	
	surface_set_target(view.surface_gizmos)
	{
		render_shader_obj = shader_map[?shader_high_aa]
		with (render_shader_obj)
		{
			shader_set(shader)
			render_set_uniform_vec2(e_uniform.SCREEN_SIZE, render_width, render_height)
			render_set_uniform(e_uniform.POWER, 0.75)
		}
		
		draw_surface_exists(view.surface_gizmos_temp, 0, 0)
		
		with (render_shader_obj)
			shader_clear()
	}
	surface_reset_target()
	
	gpu_set_texfilter(false)
	gpu_set_texrepeat(true)
	gpu_set_blendmode(bm_normal)
	
	draw_set_color(prevcolor)
	draw_set_alpha(prevalpha)
	
	camera_apply(cam_window)
	
	// Draw the new hover highlight on the next overlay update
	if (view.control_mouseon_last != view.control_mouseon)
		view.update_gizmos = true
	
	view.control_mouseon_last = view.control_mouseon
	view.control_mouseon = null
	view.surface_tool_move = setting_tool_move
	view.surface_tool_rotate = setting_tool_rotate
	view.surface_tool_scale = setting_tool_scale
	view.surface_tool_bend = setting_tool_bend
	view.surface_tool_transform = setting_tool_transform
	view.surface_mouse_x = mouse_x - content_x
	view.surface_mouse_y = mouse_y - content_y
	view.surface_mouseon = prevmouseon
	content_mouseon = prevmouseon
}

