function action_tl_play(stop = false)
{
	if (!timeline_playing)
	{
		ph_armed = true
		ph_baked_only = false
		ph_paused = false
		timeline_playing = true
		timeline_playing_start_time = current_time
		timeline_playing_start_marker = timeline_marker
		timeline_playing_last_marker = timeline_marker
		timeline_playing_start_hor_scroll = timeline.hor_scroll.value
		action_tl_play_start()
	}
	else
	{
		timeline_marker = stop ? timeline_playing_start_marker : (ph_running ? timeline_marker : round(timeline_marker))
		action_tl_play_break()
		ph_paused = (!stop && ph_running)
	}
}
