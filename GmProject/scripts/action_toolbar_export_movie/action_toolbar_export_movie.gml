function action_toolbar_export_movie()
{
	if (!physics_before_export())
		return 0
	popup_show(popup_exportmovie)
}
