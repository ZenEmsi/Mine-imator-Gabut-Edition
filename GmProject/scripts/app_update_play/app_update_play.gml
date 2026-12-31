function app_update_play()
{
	if (!timeline_playing || window_busy = "timeline/marker")
		return 0
	
	timeline_marker = timeline_playing_start_marker + ((current_time - timeline_playing_start_time) / 1000) * project_tempo
		
	if (setting_timeline_frame_snap)
		timeline_marker = floor(timeline_marker)
		
	if (timeline_repeat || timeline_seamless_repeat)
	{
		var loopend = (timeline_region_end != null ? timeline_region_end : timeline_length);
		if (timeline_marker >= loopend && (timeline_region_end != null || loopend > 0))
		{
			var carrymotion = (ph_running && ph_armed && !ph_dirty && !ph_baked_only);
			action_tl_play_beginning()
			// An automatic repeat is one more sample, not a manual rewind.
			if (carrymotion)
			{
				ph_dirty = false
				ph_frame = -1
			}
		}
	}
}
