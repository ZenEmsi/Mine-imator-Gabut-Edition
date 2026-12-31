function bluds_assessment_update()
{
	if (bluds_assessment_running && get_timer() - bluds_assessment_start_time >= 5000000)
	{
		bluds_assessment_running = false
		bluds_gpu_profile_enable(false, false)
	}
}
