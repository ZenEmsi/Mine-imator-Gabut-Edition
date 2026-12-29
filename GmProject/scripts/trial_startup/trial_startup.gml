function trial_startup()
{
	globalvar trial_version, key_current, key_current_date, key_current_date_invalid, key_expired, key_expired_dismissed;
	// This build always runs as the full version, no upgrade key needed
	trial_version = false
	
	key_current = ""
	key_current_date = 0
	key_current_date_invalid = false
	key_expired = false
	key_expired_dismissed = false
}
