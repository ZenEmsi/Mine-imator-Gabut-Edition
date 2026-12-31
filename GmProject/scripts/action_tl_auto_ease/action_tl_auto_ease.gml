/// @desc Smooths the Bezier handles for the current segment on selected timelines

function action_tl_auto_ease()
{
	var inX = ds_map_create()
	var inY = ds_map_create()
	var outX = ds_map_create()
	var outY = ds_map_create()
	var timelineSelection = ds_map_create()
	var keyframeSelection = ds_map_create()
	var targetAmount = 0

	with (obj_timeline)
	{
		if (!selected || !animated || !keyframe_current || !keyframe_next || keyframe_current = keyframe_next || keyframe_current.position != app.timeline_marker)
			continue

		var currentIndex = ds_list_find_index(keyframe_list, keyframe_current)
		var keyframeCount = ds_list_size(keyframe_list)
		if (currentIndex < 0)
			continue
		var previousMotion = 0
		var currentMotion = 0
		var nextMotion = 0
		var previousDuration = 1
		var currentDuration = max(1, keyframe_next.position - keyframe_current.position)
		var nextDuration = 1

		for (var vid = e_value.POS_X; vid <= e_value.BEND_ANGLE_Z; vid++)
		{
			var currentValue = keyframe_current.value[vid]
			var nextValue = keyframe_next.value[vid]
			currentMotion += abs(nextValue - currentValue) / (1 + abs(currentValue) + abs(nextValue))

			if (currentIndex > 0)
			{
				var previousKeyframe = keyframe_list[|currentIndex - 1]
				var previousValue = previousKeyframe.value[vid]
				previousMotion += abs(currentValue - previousValue) / (1 + abs(currentValue) + abs(previousValue))
				previousDuration = max(1, keyframe_current.position - previousKeyframe.position)
			}

			if (currentIndex + 2 < keyframeCount)
			{
				var followingKeyframe = keyframe_list[|currentIndex + 2]
				var followingValue = followingKeyframe.value[vid]
				nextMotion += abs(followingValue - nextValue) / (1 + abs(nextValue) + abs(followingValue))
				nextDuration = max(1, followingKeyframe.position - keyframe_next.position)
			}
		}

		// Use the surrounding per-frame motion to keep velocity continuous where
		// possible. A reversal or a missing neighbor eases to a gentle stop.
		var currentSpeed = currentMotion / currentDuration
		var startRatio = 0
		var endRatio = 0
		if (currentSpeed > 0)
		{
			if (currentIndex > 0)
				startRatio = clamp((previousMotion / previousDuration) / currentSpeed, 0, 1)
			if (currentIndex + 2 < keyframeCount)
				endRatio = clamp((nextMotion / nextDuration) / currentSpeed, 0, 1)
		}

		var handleX = 1 / 3
		ds_map_set(inX, id, handleX)
		ds_map_set(inY, id, handleX * startRatio)
		ds_map_set(outX, id, 1 - handleX)
		ds_map_set(outY, id, 1 - handleX * endRatio)
		targetAmount++
	}

	if (targetAmount > 0)
	{
		// tl_value_set_start edits the keyframe under the playhead. Temporarily
		// restrict its scope to the timelines with a valid outgoing segment.
		with (obj_timeline)
		{
			ds_map_set(timelineSelection, id, selected)
			if (keyframe_current)
			{
				ds_map_set(keyframeSelection, keyframe_current, keyframe_current.selected)
				keyframe_current.selected = false
			}
			selected = ds_map_exists(inX, id)
		}

		tl_value_set_start(action_tl_auto_ease, true)
		with (obj_timeline)
			if (ds_map_exists(keyframeSelection, keyframe_current))
				keyframe_current.selected = keyframeSelection[?keyframe_current]
		tl_value_set(e_value.EASE_IN_X, 0, false, false, inX)
		tl_value_set(e_value.EASE_IN_Y, 0, false, false, inY)
		tl_value_set(e_value.EASE_OUT_X, 0, false, false, outX)
		tl_value_set(e_value.EASE_OUT_Y, 0, false, false, outY)
		with (obj_timeline)
			selected = timelineSelection[?id]
		tl_value_set_done()
		app_update_tl_edit()
	}

	ds_map_destroy(inX)
	ds_map_destroy(inY)
	ds_map_destroy(outX)
	ds_map_destroy(outY)
	ds_map_destroy(timelineSelection)
	ds_map_destroy(keyframeSelection)
}
