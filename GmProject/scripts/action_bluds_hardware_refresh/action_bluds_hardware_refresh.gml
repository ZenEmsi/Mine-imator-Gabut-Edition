function action_bluds_hardware_refresh()
{
	var nextmap = json_decode(bluds_hardware_collect());
	if (ds_map_valid(nextmap))
	{
		if (ds_map_valid(bluds_hardware_info_map))
			ds_map_destroy(bluds_hardware_info_map)
		bluds_hardware_info_map = nextmap
	}
}
