function action_bluds_assessment_toggle()
{
	if (bluds_assessment_running)
	{
		bluds_assessment_running = false
		bluds_gpu_profile_enable(false, false)
	}
	else
	{
		bluds_assessment_running = true
		bluds_assessment_start_time = get_timer()
		bluds_gpu_profile_enable(true, true)
	}
}
