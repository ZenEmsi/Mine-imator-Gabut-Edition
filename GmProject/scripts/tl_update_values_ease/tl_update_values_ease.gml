/// @arg valueid
/// @arg [cachechannel]

function tl_update_values_ease(vid, cachechannel = false)
{
	var oldval, curval, nextval, val;
	oldval = value[vid]
	
	if (keyframe_animate)
	{
		curval = keyframe_current.value[vid]
		nextval = keyframe_next.value[vid]
		
		if (cachechannel && curval != nextval)
			array_push(keyframe_value_cache_channels, vid)

		if (vid >= e_value.ROT_X && vid <= e_value.ROT_Z)
		{
			var rotmode = keyframe_current.value[e_value.ROT_NEXT_INTERPOLATION];
			if (rotmode = e_rotation_next_interpolation.OBJECT)
				rotmode = (keyframe_current.value[e_value.ROT_INTERPOLATION] = e_rotation_interpolation.QUATERNION) ? e_rotation_next_interpolation.QUATERNION : e_rotation_next_interpolation.EULER

			if (rotmode = e_rotation_next_interpolation.QUATERNION)
			{
				var startrot = [keyframe_current.value[e_value.ROT_X], keyframe_current.value[e_value.ROT_Y], keyframe_current.value[e_value.ROT_Z]];
				var endrot = [keyframe_next.value[e_value.ROT_X], keyframe_next.value[e_value.ROT_Y], keyframe_next.value[e_value.ROT_Z]];
				// SLERP needs one progress value for the entire orientation.
				// Use the native Auto curve of the largest changing axis.
				var rotprogress = keyframe_progress_ease;
				if (keyframe_auto)
				{
					var dominant = 0;
					for (var axis = 1; axis < 3; axis++)
						if (abs(angle_difference_fix(endrot[axis], startrot[axis])) > abs(angle_difference_fix(endrot[dominant], startrot[dominant])))
							dominant = axis
					rotprogress = tl_update_values_auto_progress(e_value.ROT_X + dominant)
				}
				var interpolatedrot = tl_rotation_quaternion_interpolate(rotprogress, startrot, endrot);
				val = interpolatedrot[vid - e_value.ROT_X]
			}
			else
				val = tl_value_interpolate(vid, keyframe_auto ? tl_update_values_auto_progress(vid) : keyframe_progress_ease, curval, nextval)
		}
		else if (curval = nextval)
			val = curval
		else
			val = tl_value_interpolate(vid, keyframe_auto ? tl_update_values_auto_progress(vid) : keyframe_progress_ease, curval, nextval)
	}
	else if (keyframe_next)
		val = keyframe_next.value[vid]
	else
		val = value_default[vid]

	val = tl_value_clamp_constraint(vid, val)

	if (oldval != val)
	{
		// Keep explicit update_matrix callers as conservative full invalidations
		var updateflags = e_tl_update.LOCAL;
		if (vid >= e_value.POS_X && vid <= e_value.BEND_ANGLE_Z)
		{
			updateflags = e_tl_update.TRANSFORM
			if (vid >= e_value.SCA_X && vid <= e_value.SCA_Z)
				updateflags = updateflags | e_tl_update.SCALE
			else if (vid >= e_value.BEND_ANGLE_LEGACY)
				updateflags = e_tl_update.BEND
		}
		else if (vid >= e_value.PATH_OBJ && vid <= e_value.IK_STRETCH)
		{
			updateflags = e_tl_update.TRANSFORM
			if (vid >= e_value.IK_TARGET)
				updateflags = updateflags | e_tl_update.BEND
		}
		else if (vid >= e_value.LIMIT_BEND_MIN_ENABLED_X && vid <= e_value.LIMIT_BEND_MAX_Z)
			updateflags = e_tl_update.TRANSFORM | e_tl_update.BEND
		else if (vid >= e_value.COPY_BEND_TARGET && vid <= e_value.COPY_BEND_OFFSET_Z)
			updateflags = e_tl_update.TRANSFORM | e_tl_update.BEND
		else if ((vid >= e_value.LIMIT_POS_MIN_ENABLED_X && vid <= e_value.LIMIT_POS_MAX_Z) ||
				 (vid >= e_value.LIMIT_ROT_MIN_ENABLED_X && vid <= e_value.LIMIT_ROT_MAX_Z) ||
				 (vid >= e_value.LIMIT_SCALE_MIN_ENABLED_X && vid <= e_value.LIMIT_SCALE_MAX_Z))
			updateflags = e_tl_update.TRANSFORM
		else if (vid >= e_value.CAM_ROTATE && vid <= e_value.CAM_ROTATE_ANGLE_Z)
			updateflags = e_tl_update.TRANSFORM
		
		else if ((vid >= e_value.ALPHA && vid <= e_value.WIND_INFLUENCE) ||
				 (vid >= e_value.FOG_VOLUME_ENABLED && vid <= e_value.FOG_TOP_CUTOFF_SOFTNESS) ||
				 (vid >= e_value.TEXTURE_OBJ && vid <= e_value.TEXTURE_NORMAL_OBJ) || vid = e_value.VISIBLE)
			updateflags = e_tl_update.APPEARANCE
		
		else if (!((vid >= e_value.SPAWN && vid <= e_value.CAM_HEIGHT) ||
				   (vid >= e_value.CAM_FX_SHAKE_MODE && vid <= e_value.ENV_BRIGHTNESS) ||
				   (vid >= e_value.SOUND_OBJ && vid <= e_value.ITEM_NAME) ||
				   (vid >= e_value.TRANSITION && vid <= e_value.EASE_OUT_Y)))
			updateflags = e_tl_update.ALL

		update_value_flags = update_value_flags | updateflags
		value[vid] = val
		
		return true
	}
	
	return false
}
